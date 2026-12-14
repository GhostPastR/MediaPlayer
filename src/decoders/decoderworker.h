#ifndef DECODERWORKER_H
#define DECODERWORKER_H

#include <QObject>
#include <QImage>
#include <QString>

#include "pausedecoder.h"
#include "struct/mediastruct.h"

class ManagerDecoder;
class VideoGLWidget;

class DecoderWorker : public QObject, public PauseStopDecoder
{
    Q_OBJECT

public:
    explicit DecoderWorker(QObject *parent = nullptr);
    ~DecoderWorker();

    static std::optional<double> durationVideo(const QString &filePath);

    std::optional<InfoVideo> open(const QString &filePath);
    QImage extractCoverArt();
    std::optional<CodecFormat> createDecoders(VideoGLWidget *videoWidget);
    int getSecond() const;

    void pause();
    void resume();
    void close();

    float volume() const;
    void setVolume(float volume);

    void setSpeed(double speed, double seconds);

public slots:
    void start(); // запуск декодирования
    void stop();  // запрос на остановку

    void seek(double seconds);

signals:
    void frameReady(std::shared_ptr<QImage>);
    void finished();                      // декодирование завершено
    void error(const QString &message);   // ошибка
    void positionChanged(int seconds);

private:
    AVFormatContextPtr pFormatCtx_;
    std::unique_ptr<ManagerDecoder> managerDecoder_;

    std::atomic<bool> seekRequested_{};
    std::atomic<double> seekTarget_{};

    int coverStreamIndex_{-1};
    int detectMediaType_{-1};

    void finish();
};

struct DecoderWorkerDeleter {
    void operator()(DecoderWorker* decoder) const noexcept {
        decoder->stop();
        delete decoder;
    }
};

using DecoderWorkerPtr = std::unique_ptr<DecoderWorker, DecoderWorkerDeleter>;

#endif // DECODERWORKER_H
