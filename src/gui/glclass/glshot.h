#ifndef GLSHOT_H
#define GLSHOT_H

#include <QImage>
#include <QOpenGLShaderProgram>
#include <QOpenGLFunctions>

#include "gl_struct.h"

class GlShot : protected QOpenGLFunctions
{
public:
    GlShot();
    ~GlShot();

    void initialize();
    void paint(const FrameData &local, int width, int height, int devicePixelRatioF,
               bool useR8, AspectMode mode);
    int apos();

private:
    QOpenGLShaderProgram prog_;
    GLuint tex_[3] = {0, 0, 0};
    int texW_[3] = {0, 0, 0};
    int texH_[3] = {0, 0, 0};
    int aPos_{};
};

#endif // GLSHOT_H
