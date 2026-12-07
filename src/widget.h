#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QTimer>
#include <QPointer>

#include "decoders/decoderworker.h"

QT_BEGIN_NAMESPACE
namespace Ui { class Widget; }
QT_END_NAMESPACE

class VideoWidget;
class DecoderWorker;
class FormPlayList;
class VideoGLWidget;

using TimerPtr = std::unique_ptr<QTimer>;

struct DecoderWorkerDeleter {
    void operator()(DecoderWorker* decoder) const noexcept {
        decoder->stop();
        delete decoder;
    }
};

using DecoderWorkerPtr = std::unique_ptr<DecoderWorker, DecoderWorkerDeleter>;

class Widget : public QWidget
{
    Q_OBJECT

public:
    Widget(const QStringList &listFile = {}, QWidget *parent = nullptr);
    ~Widget();

    void start();

signals:
    void seekRequested(double seconds);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void on_pushButton_clicked();
    void on_pbPlay_clicked();
    void onPositionChanged(int seconds);
    void on_sliderTime_sliderMoved(int position);
    void on_cbSpeedVideo_currentIndexChanged(int index);
    void on_audioVolume_sliderMoved(int position);
    void on_pbBack_clicked();
    void on_pbNext_clicked();
    void on_pbListFile_clicked();
    void on_pbNextItem_clicked();
    void on_pbBackItem_clicked();

private:
    Ui::Widget *ui;

    bool isPaused_{true};
    bool isRewind_{};
    int durationVideo_{};
    double speedVideo_ = 1;
    QString file_;

    QThread *decodeThread_{};
    DecoderWorkerPtr decoder_{};
    TimerPtr timer_{};

//    VideoWidget *videoWidget_{};

    VideoGLWidget *videoWidget_{};
    QPointer<FormPlayList> formPlayList_;

    void openVideo();
    void closeVideo();
    void closeEvent(QCloseEvent *event);
};
#endif // WIDGET_H
