#ifndef MEDIASTRUCT_H
#define MEDIASTRUCT_H

#include <memory>
#include <string>
#include <cstdint>

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
#include <libswresample/swresample.h>
}

#include <QThread>

struct Context
{
    AVCodecContext *codec{};
    AVStream *stream{};
};

struct CodecFormat
{
    int rate{};
    int channels{};
    int sample_size{};
};

struct InfoVideo
{
    std::string format;
    uint64_t duration_sec{};
    int count_stream{};

    std::string videoCodec;
    int width{};
    int height{};

    std::string audioCodec;
    uint64_t channels{};
    int sample_rate{};
};



class Frame {
public:
    Frame() : frame_(av_frame_alloc()) {}

    AVFrame* get() const noexcept {
        return frame_.get();
    }
    AVFrame* operator->() const noexcept {
        return frame_.get();
    }
    explicit operator bool() const noexcept {
        return static_cast<bool>(frame_);
    }
    void unref() noexcept {
        if (frame_){
            av_frame_unref(frame_.get());
        }
    }
    void reset() noexcept {
        frame_.reset();
    }

private:
    struct Deleter {
        void operator()(AVFrame* f) const noexcept {
            if (f){
                av_frame_free(&f);
            }
        }
    };
    std::unique_ptr<AVFrame, Deleter> frame_;
};

struct VideoItem
{
    double pts = 0.0;
    Frame framePtr;
};



class PacketPtr {
public:
    PacketPtr() : packet_(av_packet_alloc()) {}
    PacketPtr(AVPacket* packet) : packet_(packet) {}

    AVPacket* get() const noexcept {
        return packet_.get();
    }
    AVPacket* operator->() const noexcept {
        return packet_.get();
    }
    explicit operator bool() const noexcept {
        return static_cast<bool>(packet_);
    }

    void unref() noexcept {
        if (packet_){
            av_packet_unref(packet_.get());
        }
    }
    void reset() noexcept {
        packet_.reset();
    }

private:
    struct Deleter {
        void operator()(AVPacket* packet) const noexcept {
            if (packet){
                av_packet_free(&packet);
            }
        }
    };
    std::unique_ptr<AVPacket, Deleter> packet_;
};



struct SwsDeleter {
    void operator()(SwsContext* ctx) const noexcept {
        if (ctx) {
            sws_freeContext(ctx);
        }
    }
};

using SwsContextPtr = std::unique_ptr<SwsContext, SwsDeleter>;



struct SwrDeleter {
    void operator()(SwrContext* ctx) const noexcept {
        if (ctx) {
            swr_free(&ctx);
        }
    }
};

using SwrContextPtr = std::unique_ptr<SwrContext, SwrDeleter>;



struct AVFormatInputDeleter {
    void operator()(AVFormatContext* ctx) const noexcept {
        if (ctx){
            avformat_close_input(&ctx);
        }
    }
};

using AVFormatContextPtr = std::shared_ptr<AVFormatContext>;



template<typename Thread>
struct QThreadDeleter {
    void operator()(Thread* thread) const noexcept {
        if (thread) {
            if (thread->isRunning()) {
                thread->quit();
                thread->wait();
            }
            delete thread;
        }
    }
};

template<typename Thread>
using QThreadPtr = std::unique_ptr<Thread, QThreadDeleter<Thread>>;

#endif // MEDIASTRUCT_H
