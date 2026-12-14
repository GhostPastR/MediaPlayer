#include "glart.h"

GlArt::GlArt()
{

}

GlArt::~GlArt()
{
    if (artTex_) {
        glDeleteTextures(1, &artTex_);
        artTex_ = 0;
    }
}

void GlArt::initialize()
{
    initializeOpenGLFunctions();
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

void GlArt::paint(QImage art, int width, int height, int devicePixelRatio)
{
    glViewport(0, 0, width * devicePixelRatio, height * devicePixelRatio);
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
    const int winW = width;
    const int winH = height;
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
    const int dpr = devicePixelRatio;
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
    glViewport(0, 0, width * dpr, height * dpr);
}
