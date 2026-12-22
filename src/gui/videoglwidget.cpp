#include "videoglwidget.h"
extern "C" {
#include <libavutil/frame.h>
}

#include "glclass/glart.h"
#include "glclass/glshot.h"

#include <QDebug>

VideoGLWidget::VideoGLWidget(QWidget* parent) : QOpenGLWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    glArt_ = std::make_unique<GlArt>();
    glShot_ = std::make_unique<GlShot>();
}

VideoGLWidget::~VideoGLWidget()
{
    makeCurrent();
    glArt_.reset();
    glShot_.reset();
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

void VideoGLWidget::setAspectMode(AspectMode mode)
{
    aspectMode_ = mode;
    update();
}

void VideoGLWidget::closeVideo()
{
    {
        std::lock_guard lock(mutex_);
        mode_ = Mode::Empty;
    }
    update();
}

void VideoGLWidget::initializeGL()
{
    initializeOpenGLFunctions();
    // Проверка контекста — чтобы понять, можно ли использовать GL_R8/GL_RED
    const auto fmt = context()->format();
    qDebug() << "GL context:" << fmt.majorVersion() << "." << fmt.minorVersion()
             << (fmt.profile() == QSurfaceFormat::CoreProfile ? "core" : "compat");
    useR8_ = (fmt.majorVersion() > 2);  // GL 3.0+ поддерживает GL_R8/GL_RED

    glShot_->initialize();
    glArt_->initialize();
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
        return;
    }

    if (m == Mode::Art) {
        QImage art;
        {
            std::lock_guard lock(mutex_);
            art = art_;
        }
        glArt_->paint(art, width(), height(), devicePixelRatio());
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

    if (glShot_->apos() < 0) {
        // шейдер не слинковался — рисовать нечем
        std::lock_guard lock(mutex_);
        if (frameData_.width == 0){
            std::swap(frameData_, local);
        }
        return;
    }

    glShot_->paint(local, width(), height(), devicePixelRatioF(), useR8_, aspectMode_);

    // --- возвращаем буфер в пул, чтобы submitFrame переиспользовал аллокации ---
    {
        std::lock_guard lock(mutex_);
        if (frameData_.width == 0) {
            std::swap(frameData_, local);
        }
    }
}
