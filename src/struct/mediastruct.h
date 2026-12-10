#ifndef MEDIASTRUCT_H
#define MEDIASTRUCT_H

#include <memory>
#include <string>
#include <cstdint>

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
}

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



struct SwsDeleter {
    void operator()(SwsContext* ctx) const noexcept {
        if (ctx) {
            sws_freeContext(ctx);
        }
    }
};

using SwsContextPtr = std::unique_ptr<SwsContext, SwsDeleter>;

struct VideoItem
{
    double pts = 0.0;
    Frame framePtr;
};

#endif // MEDIASTRUCT_H
