#include "videoglwidget.h"

#include <QDebug>

extern "C" {
#include <libavutil/frame.h>
}

static constexpr GLfloat Quad[] = {-1.f,-1.f, 1.f,-1.f, 1.f,1.f, -1.f,1.f};

VideoGLWidget::VideoGLWidget(QWidget* parent) : QOpenGLWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

VideoGLWidget::~VideoGLWidget()
{
    makeCurrent();
    for (auto& t : tex_){
        if (t){
            glDeleteTextures(1, &t);
        }
    }
    if (artTex_) {
        glDeleteTextures(1, &artTex_);
        artTex_ = 0;
    }
    doneCurrent();
}

void VideoGLWidget::submitFrame(const AVFrame* frame)
{
    // --- проверки входа ---
    if (!frame){
        return;
    }
    if (frame->hw_frames_ctx){
        return;
    }
    if (frame->format != AV_PIX_FMT_YUV420P){
        return;
    }
    if ((frame->width <= 0) || (frame->height <= 0)){
        return;
    }

    // --- пишем в back-буфер. Мьютекс не нужен: back не читает никто,
    //     пока мы не сделаем swap. submitFrame вызывается из одного потока. ---
    FrameData& dst = frameDataBack_;

    const int hs[3] = { frame->height, (frame->height + 1) / 2, (frame->height + 1) / 2 };
    for (int i = 0; i < 3; ++i) {
        if (!frame->data[i] || (frame->linesize[i] <= 0)){
            return;
        }

        const size_t need = size_t(frame->linesize[i]) * size_t(hs[i]);
        if (dst.plane[i].size() < need) {
            dst.plane[i].resize(need);
        }
        memcpy(dst.plane[i].data(), frame->data[i], need);
        dst.linesize[i] = frame->linesize[i];
    }
    dst.width  = frame->width;
    dst.height = frame->height;

    // --- публикуем кадр: O(1) swap под мьютексом ---
    {
        std::lock_guard lock(mutex_);
        mode_ = Mode::Video;
        std::swap(frameData_, frameDataBack_);
    }

    // update() только через очередь в GUI-поток (вызов из чужого потока)
    QMetaObject::invokeMethod(this, qOverload<>(&QWidget::update), Qt::QueuedConnection);
}

void VideoGLWidget::setCoverArt(QImage art)
{
    {
        std::lock_guard lock(mutex_);
        if (!art.isNull()) {
            art_ = std::move(art);
            mode_ = Mode::Art;
        } else {
            art_ = QImage();
            mode_ = Mode::Empty;
        }
    }
    update();
}

void VideoGLWidget::setAspectMode(VideoGLWidget::AspectMode mode)
{
    aspectMode_ = mode;
    update();
}

void VideoGLWidget::initializeGL()
{
    initializeOpenGLFunctions();
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    // Проверка контекста — чтобы понять, можно ли использовать GL_R8/GL_RED
    const auto fmt = context()->format();
    qDebug() << "GL context:" << fmt.majorVersion() << "." << fmt.minorVersion()
             << (fmt.profile() == QSurfaceFormat::CoreProfile ? "core" : "compat");
    useR8_ = (fmt.majorVersion() > 2);  // GL 3.0+ поддерживает GL_R8/GL_RED

    prog_.addShaderFromSourceCode(QOpenGLShader::Vertex, R"(
        attribute vec2 aPos;
        varying vec2 vUV;
        void main() {
            vUV = vec2((aPos.x + 1.0) * 0.5, (1.0 - aPos.y) * 0.5);
            gl_Position = vec4(aPos, 0.0, 1.0);
        })");
    prog_.addShaderFromSourceCode(QOpenGLShader::Fragment, R"(
        uniform sampler2D texY, texU, texV;
        varying vec2 vUV;
        void main() {
            float y = texture2D(texY, vUV).r;
            float u = texture2D(texU, vUV).r - 0.5;
            float v = texture2D(texV, vUV).r - 0.5;
            y = 1.164383 * (y - 0.0625);
            vec3 rgb;
            rgb.r = y + 1.792741 * v;          // BT.709
            rgb.g = y - 0.213249 * u - 0.532909 * v;
            rgb.b = y + 2.112402 * u;
            gl_FragColor = vec4(clamp(rgb, 0.0, 1.0), 1.0);
        })");

    prog_.link();
    if (!prog_.isLinked()) {
        qWarning() << "shader link failed:" << prog_.log();
        return;
    }

    aPos_ = prog_.attributeLocation("aPos");
    if (aPos_ < 0) {
        qWarning() << "attribute aPos not found";
    }

    glGenTextures(3, tex_);
    for (auto t : tex_) {
        glBindTexture(GL_TEXTURE_2D, t);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }


    // --- программа для арта ---
    artProg_.addShaderFromSourceCode(QOpenGLShader::Vertex, R"(
        attribute vec2 aPos;
        varying vec2 vUV;
        void main() {
            vUV = vec2((aPos.x + 1.0) * 0.5, (1.0 - aPos.y) * 0.5);
            gl_Position = vec4(aPos, 0.0, 1.0);
        })");
    artProg_.addShaderFromSourceCode(QOpenGLShader::Fragment, R"(
        uniform sampler2D tex;
        varying vec2 vUV;
        void main() {
            gl_FragColor = texture2D(tex, vUV);
        })");
    if (!artProg_.link()) {
        qWarning() << "art shader link failed:" << artProg_.log();
    }
    artPos_ = artProg_.attributeLocation("aPos");
    artTexLoc_ = artProg_.uniformLocation("tex");

    glGenTextures(1, &artTex_);
    glBindTexture(GL_TEXTURE_2D, artTex_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

void VideoGLWidget::paintGL()
{
    Mode m;
    {
        std::lock_guard lock(mutex_);
        m = mode_;
    }

    if (m == Mode::Empty) {
        glViewport(0, 0, width() * devicePixelRatio(), height() * devicePixelRatio());
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
    }

    if (m == Mode::Art) {
        QImage art;
        {
            std::lock_guard lock(mutex_);
            art = art_;
        }
        glViewport(0, 0, width() * devicePixelRatio(), height() * devicePixelRatio());
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        if (art.isNull()) {
            return;
        }

        // загружаем в текстуру, если нужно
        if ( artW_ != art.width() || artH_ != art.height()) {
            const QImage rgba = art.convertToFormat(QImage::Format_RGBA8888);
            glBindTexture(GL_TEXTURE_2D, artTex_);
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            glPixelStorei(GL_UNPACK_ROW_LENGTH, rgba.bytesPerLine() / 4);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, rgba.width(), rgba.height(), 0,
                         GL_RGBA, GL_UNSIGNED_BYTE, rgba.constBits());
            glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
            artW_ = rgba.width();
            artH_ = rgba.height();
        }

        // viewport с KeepAspectRatio (те же расчёты, что для видео)
        const int winW = width();
        const int winH = height();
        const float srcAspect = float(artW_) / float(artH_);
        const float winAspect = (winH > 0) ? float(winW) / float(winH) : 1.0f;

        int vpX = 0, vpY = 0, vpW = winW, vpH = winH;
        if (winAspect > srcAspect) {
            vpW = int(winH * srcAspect + 0.5f);
            vpX = (winW - vpW) / 2;
        } else {
            vpH = int(winW / srcAspect + 0.5f);
            vpY = (winH - vpH) / 2;
        }
        const int dpr = devicePixelRatio();
        glViewport(vpX * dpr, vpY * dpr, vpW * dpr, vpH * dpr);

        artProg_.bind();
        artProg_.setUniformValue(artTexLoc_, 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, artTex_);

        glEnableVertexAttribArray(artPos_);
        glVertexAttribPointer(artPos_, 2, GL_FLOAT, GL_FALSE, 0, Quad);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
        glDisableVertexAttribArray(artPos_);

        artProg_.release();
        glViewport(0, 0, width() * dpr, height() * dpr);
        return;
    }
    // --- забираем front-буфер через swap (O(1), без копирования) ---
    FrameData local;
    {
        std::lock_guard lock(mutex_);
        std::swap(local, frameData_);
    }

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    if (local.width == 0 || local.height == 0) {
        // нечего рисовать; вернём буфер обратно
        std::lock_guard lock(mutex_);
        if (frameData_.width == 0){
            std::swap(frameData_, local);
        }
        return;
    }

    if (aPos_ < 0) {
        // шейдер не слинковался — рисовать нечем
        std::lock_guard lock(mutex_);
        if (frameData_.width == 0){
            std::swap(frameData_, local);
        }
        return;
    }

    const int w[3] = { local.width,  (local.width + 1) / 2, (local.width + 1) / 2 };
    const int h[3] = { local.height, (local.height + 1) / 2, (local.height + 1) / 2 };

    for (int i = 0; i < 3; ++i) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, tex_[i]);

        if (texW_[i] != w[i] || texH_[i] != h[i]) {
            if (useR8_) {
                glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, w[i], h[i], 0,
                             GL_RED, GL_UNSIGNED_BYTE, nullptr);
            } else {
                glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE, w[i], h[i], 0,
                             GL_LUMINANCE, GL_UNSIGNED_BYTE, nullptr);
            }
            texW_[i] = w[i];
            texH_[i] = h[i];
        }

        if (local.plane[i].empty()){
            continue;
        }

        glPixelStorei(GL_UNPACK_ROW_LENGTH, local.linesize[i]);
        if (useR8_) {
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w[i], h[i],
                            GL_RED, GL_UNSIGNED_BYTE, local.plane[i].data());
        } else {
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w[i], h[i],
                            GL_LUMINANCE, GL_UNSIGNED_BYTE, local.plane[i].data());
        }
    }
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);

    prog_.bind();
    prog_.setUniformValue("texY", 0);
    prog_.setUniformValue("texU", 1);
    prog_.setUniformValue("texV", 2);

    const int winW = this->width();
    const int winH = this->height();

    const float srcAspect = float(local.width) / float(local.height);
    const float winAspect = (winH > 0) ? float(winW) / float(winH) : 1.0f;

    int vpX = 0, vpY = 0, vpW = winW, vpH = winH;
    if (aspectMode_ == AspectMode::Letterbox) {
        if (winAspect > srcAspect) {
            // окно шире видео → полосы слева/справа
            vpW = int(winH * srcAspect + 0.5f);
            vpX = (winW - vpW) / 2;
        } else {
            // окно выше видео → полосы сверху/снизу
            vpH = int(winW / srcAspect + 0.5f);
            vpY = (winH - vpH) / 2;
        }
    }
    // для AspectMode::Stretch viewport остаётся полным (winW x winH)

    glViewport(vpX, vpY, vpW, vpH);

    glEnableVertexAttribArray(aPos_);
    glVertexAttribPointer(aPos_, 2, GL_FLOAT, GL_FALSE, 0, Quad);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    glDisableVertexAttribArray(aPos_);

    prog_.release();
    // восстановить полный viewport, чтобы следующий QPainter/GL не страдал
    glViewport(0, 0, width() * devicePixelRatioF(), height() * devicePixelRatioF());

    // --- возвращаем буфер в пул, чтобы submitFrame переиспользовал аллокации ---
    {
        std::lock_guard lock(mutex_);
        if (frameData_.width == 0) {
            std::swap(frameData_, local);
        }
    }
}
