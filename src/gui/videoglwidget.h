#ifndef VIDEOGLWIDGET_H
#define VIDEOGLWIDGET_H

#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QMutex>

class AVFrame;

class VideoGLWidget : public QOpenGLWidget, protected QOpenGLFunctions
{
    Q_OBJECT
public:
    explicit VideoGLWidget(QWidget* parent = nullptr);
    ~VideoGLWidget();

    // Вызывать из декодерного потока: кладём плоскости YUV420P и просим перерисовать
    void submitFrame(const AVFrame* frame);

private slots:
    void repaintQueued();

protected:
    void initializeGL() override;
    void paintGL();

private:
    QOpenGLShaderProgram prog_;
    GLuint tex_[3] = {0, 0, 0};
    int texW_[3] = {0, 0, 0};
    int texH_[3] = {0, 0, 0};
    QMutex mtx_;
    std::vector<uint8_t> plane_[3];
    int linesize_[3] = {0, 0, 0};
    int width_ = 0;
    int height_ = 0;
};
#endif // VIDEOGLWIDGET_H
