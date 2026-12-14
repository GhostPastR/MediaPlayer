#ifndef GLART_H
#define GLART_H

#include <QImage>
#include <QOpenGLShaderProgram>
#include <QOpenGLFunctions>

#include "gl_struct.h"

class GlArt : protected QOpenGLFunctions
{
public:
    GlArt();
    ~GlArt();

    void initialize();
    void paint(QImage art, int width, int height, int devicePixelRatio);

private:
    GLuint artTex_ = 0;
    int artW_ = 0;
    int artH_ = 0;
    QOpenGLShaderProgram artProg_;   // отдельная программа для арта
    int artPos_ = -1;
    int artTexLoc_ = -1;
};

#endif // GLART_H
