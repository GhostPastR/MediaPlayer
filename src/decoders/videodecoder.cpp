#include "videodecoder.h"

#include "struct/mediaclock.h"
#include "struct/barrier.h"
#include "gui/videoglwidget.h"

#include <QDebug>

constexpr int countPacket = 10;

VideoDecoder::VideoDecoder(AVFormatContext *formatContext, VideoGLWidget *videoWidget,
                           std::shared_ptr<PacketQueue> queue,
                           std::shared_ptr<MediaClock> mediaClock,
                           std::shared_ptr<Barrier> barrier, QObject *parent) : QThread(parent)
{
    formatContext_ = formatContext;
    videoWidget_ = videoWidget;
    queue_ = queue;
    mediaClock_ = mediaClock;
    barrier_ = barrier;
}

VideoDecoder::~VideoDecoder()
{
    if (thread_.joinable()){
        thread_.join();
    }
    if(context_.codec){
        avcodec_free_context(&context_.codec);
    }
}

void VideoDecoder::pause()
{
    PauseStopDecoder::pausePlayback();
}

void VideoDecoder::resume()
{
    {
        std::lock_guard<std::mutex> lock(pauseMutex_);
        paused_ = false;
    }
    cvPause_.notify_all();
}

void VideoDecoder::setSpeed(double speed)
{
    speedChanged_ = true;
}

void VideoDecoder::stop()
{
    stopPlayback();
    if (queue_) {
        queue_->abort();
    }
}

void VideoDecoder::seekFlush(double targetSec)
{
    flushRequested_ = true;
    flushRequestedProcessing_ = true;
    seekTargetSec_ = targetSec;
}

void VideoDecoder::run()
{
    decoder();
}

void VideoDecoder::decoder()
{
    AVRational timeBase = context_.stream->time_base;

    Frame frame;
    Frame hwFrame;
    SwsContextPtr swsContext;

    auto mediaQueue = std::make_shared<MediaQueue>(countPacket);
    thread_ = std::thread([this, mediaQueue]() {
        frameProcessing(mediaQueue);
    });

    while (!stopRequested_) {
        waitPaused();
        barrier_->arrive_and_wait();
        if (flushRequested_.exchange(false)) {
            mediaQueue->clear();
            // Обработка перемотки — сброс буферов декодера
            avcodec_flush_buffers(context_.codec);
            continue;
        }

        auto packet = queue_->pop();
        if (!packet.has_value() || !packet.value()){
            continue;
        }

        avcodec_send_packet(context_.codec, packet.value());
        AVPacket* p = packet.value();
        av_packet_free(&p);

        while ((avcodec_receive_frame(context_.codec, frame.get()) == 0) && !stopRequested_) {
            AVFrame* srcFrame = frame.get();
            if (frame->hw_frames_ctx) {
                if (av_hwframe_transfer_data(hwFrame.get(), frame.get(), 0) < 0) {
                    av_frame_unref(frame.get());
                    continue;
                }
                hwFrame->pts = frame->pts;
                srcFrame = hwFrame.get();
            }

            createSwsContext(swsContext, srcFrame);

            if (srcFrame->flags & AV_FRAME_FLAG_CORRUPT){
                av_frame_unref(frame.get());
                continue;
            }
            if (srcFrame->pts == AV_NOPTS_VALUE){
                av_frame_unref(frame.get());
                continue;
            }

            auto time = srcFrame->pts * av_q2d(timeBase);
            if (time < seekTargetSec_) {
                av_frame_unref(frame.get());
                continue;
            }

//            auto image = QImage(srcFrame->width, srcFrame->height, QImage::Format_RGB32);
//            uint8_t* destData[4] = { image.bits(), nullptr, nullptr, nullptr };
//            int destLinesize[4]  = { (int)image.bytesPerLine(), 0, 0, 0 };

//            sws_scale(swsContext.get(), srcFrame->data, srcFrame->linesize, 0,
//                      srcFrame->height, destData, destLinesize);

//            VideoItem item;
//            item.pts = time;
//            item.image = std::move(image);
//            mediaQueue->push(std::move(item));

            Frame yuv;
            yuv->format = AV_PIX_FMT_YUV420P;
            yuv->width  = srcFrame->width;
            yuv->height = srcFrame->height;
            av_frame_get_buffer(yuv.get(), 0);
            av_frame_make_writable(yuv.get());

            sws_scale(swsContext.get(), srcFrame->data, srcFrame->linesize, 0,
                      srcFrame->height, yuv->data, yuv->linesize);

            VideoItem item;
            item.pts = time;
            item.framePtr = std::move(yuv);
            mediaQueue->push(std::move(item));

            av_frame_unref(hwFrame.get());
            av_frame_unref(frame.get());
        }
    }
    qDebug() << "[VideoDecoder] завершён";
}

void VideoDecoder::frameProcessing(std::shared_ptr<MediaQueue> queue)
{
    std::deque<VideoItem> pendingVideo;
    while (!stopRequested_) {
        waitPaused();
        barrier_->arrive_and_wait();
        if (flushRequestedProcessing_.exchange(false)) {
            pendingVideo.clear();
        }

        while (!pendingVideo.empty()) {
            if(speedChanged_.exchange(false)){
                pendingVideo.clear();
                continue;
            }
            auto &front = pendingVideo.front();
            double ref = mediaClock_ ? mediaClock_->getReferenceTime() : 0.0;
            if (front.pts <= ref) {
                videoWidget_->submitFrame(front.framePtr.get());
//                emit frameReady(std::make_shared<QImage>(std::move(front.image)));
                pendingVideo.pop_front();
            } else {
                break;
            }
        }

        auto item = queue->pop();
        if(!item.has_value()){
            continue;
        }

        double ref = mediaClock_ ? mediaClock_->getReferenceTime() : 0.0;
        if (item.value().pts > ref) {
            pendingVideo.push_back(std::move(item.value()));
        } else {
            videoWidget_->submitFrame(item.value().framePtr.get());
//            emit frameReady(std::make_shared<QImage>(std::move(item.value().image)));
        }

    }
    qDebug() << "[FrameProcessing] завершён";
}

bool VideoDecoder::createContext(int videoIdx)
{
    if(formatContext_){
        AVStream *stream = formatContext_->streams[videoIdx];
        const AVCodec *decoder = avcodec_find_decoder(stream->codecpar->codec_id);
        if (!decoder) {
            qDebug() << "Video decoder not found";
            return false;
        }
        qDebug() << "decoder:" << decoder->name;
        AVCodecContext *codec = avcodec_alloc_context3(decoder);

        codec->thread_count = 0;  // 0 = авто (по числу ядер CPU)
        codec->thread_type = FF_THREAD_FRAME | FF_THREAD_SLICE;

        avcodec_parameters_to_context(codec, stream->codecpar);
        codec->flags |= AV_CODEC_FLAG_OUTPUT_CORRUPT;

        AVBufferRef* hwCtx = nullptr;
        if (av_hwdevice_ctx_create(&hwCtx, AV_HWDEVICE_TYPE_DXVA2, nullptr, nullptr, 0) >= 0) {
            codec->hw_device_ctx = av_buffer_ref(hwCtx); // декодер владеет своей ссылкой
            codec->get_format = [](AVCodecContext*, const enum AVPixelFormat* fmts) {
                for (auto* p = fmts; *p != AV_PIX_FMT_NONE; ++p)
                    if (*p == AV_PIX_FMT_DXVA2_VLD) return AV_PIX_FMT_DXVA2_VLD;
                return fmts[0];
            };
            av_buffer_unref(&hwCtx); // ОДИН unref — нашу исходную ссылку отпускаем
        } else {
            // DXVA2 недоступен (нет в сборке FFmpeg или нет D3D9) — софт-декод
            qDebug() << "DXVA2 недоступен, работаем софт-декодом";
        }

        if (avcodec_open2(codec, decoder, nullptr) < 0) {
            avcodec_free_context(&codec);
            return false;
        }
        context_ = {codec, stream};
        return true;
    }
    return false;
}

bool VideoDecoder::createSwsContext(SwsContextPtr &contextPtr, AVFrame* frame)
{
    static int lastW = -1, lastH = -1, lastFmt = -1;

    if (!contextPtr || lastW != frame->width || lastH != frame->height || lastFmt != frame->format) {
        auto ptr = sws_getContext(frame->width, frame->height,
            (AVPixelFormat)frame->format, frame->width, frame->height,
            AV_PIX_FMT_YUV420P, SWS_POINT | SWS_ACCURATE_RND, nullptr, nullptr, nullptr);
        if (!ptr) {
            av_frame_unref(frame);
            return false;
        }
        contextPtr.reset(ptr);

        lastW = frame->width;
        lastH = frame->height;
        lastFmt = frame->format;
    }
    return true;
}
