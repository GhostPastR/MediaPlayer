#ifndef GL_STRUCT_H
#define GL_STRUCT_H

#include <vector>
#include <array>

#include <QOpenGLFunctions>

static constexpr GLfloat Quad[] = {-1.f,-1.f, 1.f,-1.f, 1.f,1.f, -1.f,1.f};

struct FrameData {
    std::vector<uint8_t> plane[3];
    std::array<int, 3> linesize = {0, 0, 0};
    int width = 0;
    int height = 0;
};

enum class Mode {
    Empty,
    Art,
    Video
};

enum class AspectMode {
    Letterbox,
    Stretch
};

#endif // GL_STRUCT_H
