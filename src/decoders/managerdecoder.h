#ifndef MANAGERDECODER_H
#define MANAGERDECODER_H

#include <memory>

#include "struct/mediastruct.h"
#include "struct/safequeue.h"

class VideoDecoder;
class AudioDecoder;
class MediaClock;
class Barrier;
class VideoGLWidget;

using PacketQueue = SafeQueue<PacketPtr>;

class ManagerDecoder
{
public:
    ManagerDecoder(int videoIndex, int audioIndex);
    ~ManagerDecoder();

    VideoDecoder* getVideoDecoder() const;
    AudioDecoder* getAudioDecoder() const;

    int getVideoIndex() const;
    int getAudioIndex() const;

    std::optional<CodecFormat> createDecoders(AVFormatContextPtr formatContext,
                                              VideoGLWidget *videoWidget, int detectMediaType);

    bool start();
    void stop();
    void pause();
    void resume();
    void close();

    float volumeAudio() const;
    void setVolumeAudio(float volume);

    int getTimeSec() const;

    void setSpeed(double speed);

    void seekFlush(double seconds);

    void clearQueue();
    void addBackPacket();
    void addPacket(int indexStream, PacketPtr packet);

    void barrierWait();
    void barrierRelease();

private:
    const int videoIndex_;
    const int audioIndex_;

    VideoDecoder* videoDecoder_{};
    AudioDecoder* audioDecoder_{};

    std::shared_ptr<MediaClock> mediaClock_;
    std::shared_ptr<Barrier> barrier_;

    std::shared_ptr<PacketQueue> videoQueue_;
    std::shared_ptr<PacketQueue> audioQueue_;
};

#endif // MANAGERDECODER_H
