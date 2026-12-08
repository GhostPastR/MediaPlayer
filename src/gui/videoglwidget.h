#ifndef VIDEOGLWIDGET_H
#define VIDEOGLWIDGET_H

#include <mutex>

#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>

class AVFrame;

class VideoGLWidget : public QOpenGLWidget, protected QOpenGLFunctions
{
    Q_OBJECT
public:
    explicit VideoGLWidget(QWidget* parent = nullptr);
    ~VideoGLWidget();

    // Вызывать из декодерного потока: кладём плоскости YUV420P и просим перерисовать
    void submitFrame(const AVFrame* frame);
    void setCoverArt(std::shared_ptr<QImage> art);

private slots:
    void repaintQueued();

protected:
    void initializeGL() override;
    void paintGL();

private:
    enum class Mode { Empty, Art, Video };

    QOpenGLShaderProgram prog_;
    GLuint tex_[3] = {0, 0, 0};
    int texW_[3] = {0, 0, 0};
    int texH_[3] = {0, 0, 0};
    mutable std::mutex mutex_;
    std::vector<uint8_t> plane_[3];
    int linesize_[3] = {0, 0, 0};
    int width_ = 0;
    int height_ = 0;
    Mode mode_ = Mode::Empty;
    QImage art_;
};
#endif // VIDEOGLWIDGET_H
