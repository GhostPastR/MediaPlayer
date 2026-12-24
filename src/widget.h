#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QTimer>
#include <QPointer>

#include "decoders/decoderworker.h"
#include "controller/commandparser.h"

QT_BEGIN_NAMESPACE
namespace Ui { class Widget; }
QT_END_NAMESPACE

class DecoderWorker;
class FormPlayList;
class VideoGLWidget;
class QHBoxLayout;
class VoiceController;
class QMenu;
class QLabel;
class AnimationPanel;
class ResourceLoader;

using TimerPtr = std::unique_ptr<QTimer>;

class Widget : public QWidget
{
    Q_OBJECT

public:
    Widget(QWidget *parent = nullptr);
    ~Widget();

    void init(const QStringList &listFile = {});
    void start();

signals:
    void seekRequested(double seconds);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void resizeEvent(QResizeEvent *e) override;

private slots:
    void on_pbOpenFile_clicked();
    void on_pbPlay_clicked();
    void onPositionChanged(int seconds);
    void on_sliderTime_sliderMoved(int position);
    void on_audioVolume_sliderMoved(int position);
    void on_pbBack_clicked();
    void on_pbNext_clicked();
    void on_pbNextItem_clicked();
    void on_pbBackItem_clicked();

private:
    Ui::Widget *ui;

    bool isPaused_{true};
    bool isRewind_{};
    int durationVideo_{};
    double speedVideo_ = 1;
    int volumeAudio_{};
    QString file_;
    bool isMaximized_{};

    QThreadPtr<QThread> decodeThread_;
    DecoderWorkerPtr decoder_{};
    TimerPtr timer_{};

    VideoGLWidget *videoWidget_{};
    QPointer<FormPlayList> formPlayList_;

    std::shared_ptr<VoiceController> voiceController_;
    QThreadPtr<ResourceLoader> loadVoice_;

    QHBoxLayout *layout_{};
    QMenu *speedMenu_{};
    QAction* audioCommands_{};
    QAction* sideRatio_{};

    CommandParser parser_;
    QLabel *valueTime_{};

    std::unique_ptr<AnimationPanel> animationPanel_;

    void initMenu();
    void openVideo();
    void closeVideo();
    void playOnStop(bool flag);
    void handleCommand(const CommandParser::Result &command);
    void selectSpeedFromParam(double param);
    void showCommandHelp();
    void showHotkeysHelp();
    void showHelp();
    void resetTimer();
    void setAudioVolume(int volume);
};
#endif // WIDGET_H
