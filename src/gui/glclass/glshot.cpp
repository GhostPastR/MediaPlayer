#include "glshot.h"

GlShot::GlShot()
{

}

GlShot::~GlShot()
{
    for (auto& t : tex_){
        if (t){
            glDeleteTextures(1, &t);
        }
    }
}

void GlShot::initialize()
{
    initializeOpenGLFunctions();
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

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
}

void GlShot::paint(const FrameData &local, int width, int height, int devicePixelRatioF,
                   bool useR8, AspectMode mode)
{
    const int w[3] = { local.width,  (local.width + 1) / 2, (local.width + 1) / 2 };
    const int h[3] = { local.height, (local.height + 1) / 2, (local.height + 1) / 2 };

    for (int i = 0; i < 3; ++i) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, tex_[i]);

        if (texW_[i] != w[i] || texH_[i] != h[i]) {
            if (useR8) {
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
        if (useR8) {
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

    const int winW = width;
    const int winH = height;

    const float srcAspect = float(local.width) / float(local.height);
    const float winAspect = (winH > 0) ? float(winW) / float(winH) : 1.0f;

    int vpX = 0, vpY = 0, vpW = winW, vpH = winH;
    if (mode == AspectMode::Letterbox) {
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
    glViewport(vpX, vpY, vpW, vpH);

    glEnableVertexAttribArray(aPos_);
    glVertexAttribPointer(aPos_, 2, GL_FLOAT, GL_FALSE, 0, Quad);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    glDisableVertexAttribArray(aPos_);

    prog_.release();
    // восстановить полный viewport, чтобы следующий QPainter/GL не страдал
    glViewport(0, 0, width * devicePixelRatioF, height * devicePixelRatioF);
}

int GlShot::apos()
{
    return aPos_;
}
