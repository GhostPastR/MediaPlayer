#ifndef VIDEODECODER_H
#define VIDEODECODER_H

#include <memory>
#include <QImage>
#include <QThread>

#include "pausedecoder.h"
#include "struct/mediastruct.h"
#include "struct/safequeue.h"

class Barrier;
class MediaClock;
class VideoGLWidget;

using MediaQueue = SafeQueue<VideoItem>;
using PacketQueue = SafeQueue<PacketPtr>;

class VideoDecoder : public QThread, public PauseStopDecoder
{
    Q_OBJECT

public:
    VideoDecoder(AVFormatContextPtr formatContext, VideoGLWidget *videoWidget,
                 std::shared_ptr<PacketQueue> queue, std::shared_ptr<MediaClock> mediaClock,
                 std::shared_ptr<Barrier> barrier, QObject *parent = nullptr);
    ~VideoDecoder();

    bool createContext(int videoIdx);

    void stop();
    void seekFlush(double targetSec);

    void pause();
    void resume();

    void setSpeed(double speed);

signals:
    void frameReady(std::shared_ptr<QImage> frame);

protected:
    void run() override;

private:
    AVFormatContextPtr formatContext_{};
    VideoGLWidget *videoWidget_{};
    std::shared_ptr<PacketQueue> queue_;
    Context context_;
    std::atomic<bool> flushRequested_{};
    std::atomic<bool> flushRequestedProcessing_{};
    std::atomic<double> seekTargetSec_{};
    std::shared_ptr<Barrier> barrier_;
    std::shared_ptr<Barrier> barrierVideo_;
    std::shared_ptr<MediaClock> mediaClock_;
    std::atomic<bool> speedChanged_{};
    std::thread thread_;

    bool createSwsContext(SwsContextPtr &contextPtr, AVFrame *frame);
    void decoder();
    void frameProcessing(std::shared_ptr<MediaQueue> queue);
};

#endif // VIDEODECODER_H
