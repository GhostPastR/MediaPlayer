#ifndef VIDEOGLWIDGET_H
#define VIDEOGLWIDGET_H

#include <mutex>
#include <array>
#include <vector>

#include <QImage>
#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>

#include "glclass/gl_struct.h"

class AVFrame;
class GlArt;
class GlShot;

class VideoGLWidget : public QOpenGLWidget, protected QOpenGLFunctions
{
    Q_OBJECT
public:
    explicit VideoGLWidget(QWidget* parent = nullptr);
    ~VideoGLWidget();

    // Вызывать из декодерного потока: кладём плоскости YUV420P и просим перерисовать
    void submitFrame(const AVFrame* frame);
    void setCoverArt(QImage art);
    void setAspectMode(AspectMode mode);
    void closeVideo();

protected:
    void initializeGL() override;
    void paintGL();

private:
    AspectMode aspectMode_ = AspectMode::Letterbox;

    FrameData frameData_;       // front: читает paintGL (под mutex_)
    FrameData frameDataBack_;   // back:  пишет submitFrame (только декодерный поток)
    Mode mode_ = Mode::Empty;
    QImage art_;
    bool useR8_{};

    std::unique_ptr<GlArt> glArt_;
    std::unique_ptr<GlShot> glShot_;

    mutable std::mutex mutex_;
};
#endif // VIDEOGLWIDGET_H
