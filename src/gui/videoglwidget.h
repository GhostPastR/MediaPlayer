#ifndef VIDEOGLWIDGET_H
#define VIDEOGLWIDGET_H

#include <mutex>
#include <array>
#include <vector>

#include <QImage>
#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>

class AVFrame;

class VideoGLWidget : public QOpenGLWidget, protected QOpenGLFunctions
{
    Q_OBJECT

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


public:
    enum class AspectMode {
        Letterbox,
        Stretch
    };

    explicit VideoGLWidget(QWidget* parent = nullptr);
    ~VideoGLWidget();

    // Вызывать из декодерного потока: кладём плоскости YUV420P и просим перерисовать
    void submitFrame(const AVFrame* frame);
    void setCoverArt(QImage art);
    void setAspectMode(AspectMode mode);

protected:
    void initializeGL() override;
    void paintGL();

private:
    AspectMode aspectMode_ = AspectMode::Letterbox;
    QOpenGLShaderProgram prog_;
    GLuint tex_[3] = {0, 0, 0};
    int texW_[3] = {0, 0, 0};
    int texH_[3] = {0, 0, 0};

    FrameData frameData_;       // front: читает paintGL (под mutex_)
    FrameData frameDataBack_;   // back:  пишет submitFrame (только декодерный поток)
    int aPos_{};
    Mode mode_ = Mode::Empty;
    QImage art_;
    bool useR8_{};


    GLuint artTex_ = 0;
    int artW_ = 0;
    int artH_ = 0;
    QOpenGLShaderProgram artProg_;   // отдельная программа для арта
    int artPos_ = -1;
    int artTexLoc_ = -1;

    mutable std::mutex mutex_;
};
#endif // VIDEOGLWIDGET_H
