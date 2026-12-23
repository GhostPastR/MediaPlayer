#ifndef AUDIODECODER_H
#define AUDIODECODER_H

#include <memory>
#include <QThread>

#include "pausedecoder.h"
#include "struct/mediastruct.h"
#include "struct/safequeue.h"

class SwrContext;
class AVFormatContext;
class MediaClock;
class AudioDevice;
class Barrier;

using PacketQueue = SafeQueue<PacketPtr>;

class AudioDecoder : public QThread, public PauseStopDecoder
{
    Q_OBJECT
public:
    AudioDecoder(AVFormatContextPtr formatContext, std::shared_ptr<PacketQueue> queue,
                 std::shared_ptr<MediaClock> mediaClock, std::shared_ptr<Barrier> barrier,
                 QObject *parent = nullptr);
    ~AudioDecoder();

    void setDetectMediaType(int detectMediaType);

    void pause();
    void resume();

    float volume() const;
    void setVolume(float volume);

    std::optional<CodecFormat> createContext(int audioIndex);

    void stop();
    void seekFlush(double targetSec);

    void setSpeed(double speed);

signals:
    void positionChanged(int seconds);

protected:
    void run() override;

private:
    AVFormatContextPtr formatContext_;
    std::shared_ptr<PacketQueue> queue_;
    std::shared_ptr<MediaClock> mediaClock_;
    Context context_;

    std::atomic<bool> flushRequested_{};
    std::atomic<double> speed_{1.0};
    std::atomic<double> seekTargetSec_{};

    std::unique_ptr<AudioDevice> audioDevice_;
    std::shared_ptr<Barrier> barrier_;

    int detectMediaType_{2};
    float volumeAudio_{};

    void decoder();
    void soundAmplification(Frame &fltFrame);
};

#endif // AUDIODECODER_H
