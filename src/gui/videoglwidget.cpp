#include "videoglwidget.h"

extern "C" {
#include <libavformat/avformat.h>
}

VideoGLWidget::VideoGLWidget(QWidget* parent) : QOpenGLWidget(parent)
{

}

VideoGLWidget::~VideoGLWidget()
{
    makeCurrent();
    for (auto& t : tex_){
        if (t){
            glDeleteTextures(1, &t);
            doneCurrent();
        }
    }
}

void VideoGLWidget::submitFrame(const AVFrame* frame)
{
    QMutexLocker l(&mtx_);
    for (int i = 0; i < 3; ++i) {
        plane_[i].assign(frame->data[i],
                         frame->data[i] + frame->linesize[i] * (i == 0 ? frame->height : frame->height / 2));
        linesize_[i] = frame->linesize[i];
    }
    width_ = frame->width;
    height_ = frame->height;
    QMetaObject::invokeMethod(this, "repaintQueued", Qt::QueuedConnection);
}

void VideoGLWidget::repaintQueued()
{
    update();
}

void VideoGLWidget::initializeGL()
{
    initializeOpenGLFunctions();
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
    glGenTextures(3, tex_);
    for (auto t : tex_) {
        glBindTexture(GL_TEXTURE_2D, t);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
}

void VideoGLWidget::paintGL()
{
    if (width_ == 0){
        return;
    }
    QMutexLocker l(&mtx_);
    int hs[3] = { height_, height_ / 2, height_ / 2 };
    for (int i = 0; i < 3; ++i) {
        glBindTexture(GL_TEXTURE_2D, tex_[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE, width_ >> (i ? 1 : 0), hs[i], 0,
                     GL_LUMINANCE, GL_UNSIGNED_BYTE, nullptr);
        // копируем построчно (в буфере может быть padding из linesize)
        for (int r = 0; r < hs[i]; ++r){
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, r, width_ >> (i ? 1 : 0), 1,
                            GL_LUMINANCE, GL_UNSIGNED_BYTE, plane_[i].data() + r * linesize_[i]);
        }
    }
    prog_.bind();
    prog_.setUniformValue("texY", 0);
    prog_.setUniformValue("texU", 1);
    prog_.setUniformValue("texV", 2);
    for (int i = 0; i < 3; ++i) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, tex_[i]);
    }

    GLfloat verts[8] = {-1.f,-1.f, 1.f,-1.f, 1.f,1.f, -1.f,1.f};
    GLfloat uv[8]    = {0.f,1.f, 1.f,1.f, 1.f,0.f, 0.f,0.f};
    int aPos = prog_.attributeLocation("aPos");
    glViewport(0, 0, this->width(), this->height());
    glClearColor(0.f, 0.f, 0.f, 1.f); glClear(GL_COLOR_BUFFER_BIT);
    glVertexAttribPointer(aPos, 2, GL_FLOAT, GL_FALSE, 0, verts);
    glEnableVertexAttribArray(aPos);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 0, uv);
    glEnableVertexAttribArray(1);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}
