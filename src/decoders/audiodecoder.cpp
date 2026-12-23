#include "audiodecoder.h"

#include "struct/mediaclock.h"
#include "struct/barrier.h"
#include "device/audiodevice.h"
#include "device/processordelegate.h"

#include "device/rubberbandprocessor.h"

#include <QDebug>

AudioDecoder::AudioDecoder(AVFormatContextPtr formatContext, std::shared_ptr<PacketQueue> queue,
                           std::shared_ptr<MediaClock> mediaClock, std::shared_ptr<Barrier> barrier,
                           QObject *parent) : QThread(parent)
{
    formatContext_ = formatContext;
    queue_ = queue;
    mediaClock_ = mediaClock;
    barrier_ = barrier;
}

AudioDecoder::~AudioDecoder()
{
    if(context_.codec){
        avcodec_free_context(&context_.codec);
    }
}

void AudioDecoder::setDetectMediaType(int detectMediaType)
{
    detectMediaType_ = detectMediaType;
}

void AudioDecoder::pause()
{
    pausePlayback();
    if(audioDevice_){
        audioDevice_->setPause(true);
    }
    if(mediaClock_){
        mediaClock_->pause();
    }
}

void AudioDecoder::resume()
{
    resumePlayback();
    if(audioDevice_){
        audioDevice_->setPause(false);
    }
    if(mediaClock_){
        mediaClock_->resume();
    }
}

float AudioDecoder::volume() const
{
    if(audioDevice_){
        return audioDevice_->volume();
    }
    return {};
}

void AudioDecoder::setVolume(float volume)
{
    if(audioDevice_){
        audioDevice_->setVolume(volume);
    }
    else{
        volumeAudio_ = volume;
    }
}

void AudioDecoder::stop()
{
    stopPlayback();
    if(audioDevice_){
        audioDevice_->clearPcmRb();
    }
    queue_->abort();
}

void AudioDecoder::seekFlush(double targetSec)
{
    flushRequested_ = true;
    if (mediaClock_){
        mediaClock_->setAudioEnded(false);
    }
    seekTargetSec_ = targetSec;
}

void AudioDecoder::setSpeed(double speed)
{
    qDebug() << "[AudioDecoder] setSpeed:" << speed;
    speed_ = speed;
}

void AudioDecoder::run()
{
    decoder();
}

std::optional<CodecFormat> AudioDecoder::createContext(int audioIndex)
{
    if(formatContext_){
        AVStream *stream = formatContext_->streams[audioIndex];
        const AVCodec *decoder = avcodec_find_decoder(stream->codecpar->codec_id);
        if (!decoder) {
            qDebug() << "Video decoder not found";
            return {};
        }
        AVCodecContext *codec = avcodec_alloc_context3(decoder);
        avcodec_parameters_to_context(codec, stream->codecpar);
        if (avcodec_open2(codec, decoder, nullptr) < 0) {
            avcodec_free_context(&codec);
            return {};
        }
        context_ = {codec, stream};
        CodecFormat codecFormat;
        codecFormat.rate = codec->sample_rate;
        codecFormat.channels = codec->ch_layout.nb_channels;
        codecFormat.sample_size = 16;
        return codecFormat;
    }
    return {};
}

void AudioDecoder::decoder()
{
    AVChannelLayout out_layout;
    av_channel_layout_default(&out_layout, 2); // 2 канала = стерео
    AVChannelLayout in_layout;
    av_channel_layout_default(&in_layout, context_.codec->ch_layout.nb_channels);

    SwrContext* temp{};
    auto ret = swr_alloc_set_opts2(&temp,
                                   &out_layout,
                                   AV_SAMPLE_FMT_FLTP,
                                   context_.codec->sample_rate,
                                   &context_.codec->ch_layout,
                                   context_.codec->sample_fmt,
                                   context_.codec->sample_rate,
                                   0, nullptr);
    if (ret < 0 || !temp) {
        qDebug() << "[AudioDecoder] swr_alloc_set_opts2(in) failed";
        return;
    }
    SwrContextPtr swrCtxIn(std::exchange(temp, nullptr));
    if (swr_init(swrCtxIn.get()) < 0) {
        qDebug() << "[AudioDecoder] swr_init(in) failed";
        return;
    }

    // 2) Выходной SwrContext: FLTP -> S16
    ret = swr_alloc_set_opts2(&temp,
                              &out_layout,
                              AV_SAMPLE_FMT_S16,
                              context_.codec->sample_rate,
                              &out_layout,
                              AV_SAMPLE_FMT_FLTP,
                              context_.codec->sample_rate,
                              0, nullptr);
    if (ret < 0 || !temp) {
        qDebug() << "[AudioDecoder] swr_alloc_set_opts2(out) failed";
        return;
    }
    SwrContextPtr swrCtxOut(std::exchange(temp, nullptr));
    if (swr_init(swrCtxOut.get()) < 0) {
        qDebug() << "[AudioDecoder] swr_init(out) failed";
        return;
    }
    auto type = (detectMediaType_ == 0) ? ProcessorType::RubberBand : ProcessorType::Sonic;
    ProcessorDelegate pd(type, context_.codec->sample_rate, 2);
    pd.setSpeed(speed_.load());

    audioDevice_ = std::make_unique<AudioDevice>(context_.codec->sample_rate);
    audioDevice_->setVolume(volumeAudio_);

    Frame frame;
    Frame fltFrame;
    Frame filteredFrame;
    AVRational timeBase = context_.stream->time_base;

    int64_t outputSamplesWritten = 0;
    while (!stopRequested_) {
        waitPaused();
        barrier_->arrive_and_wait(0);
        if (flushRequested_.exchange(false)) {
            avcodec_flush_buffers(context_.codec);
            pd.reset();
            pd.setSpeed(speed_.load());
            outputSamplesWritten = 0;
            if(audioDevice_){
                audioDevice_->clearPcmRb();
            }
        }

        auto packet = queue_->pop();
        if (!packet.has_value()) {
            continue;
        }
        if (!packet.value()) {
            if (mediaClock_) {
                mediaClock_->setAudioEnded(true);
            }
            while (audioDevice_->notEmptyPcmRb() && !stopRequested_) {
                std::this_thread::yield();
            }
            continue;
        }
        avcodec_send_packet(context_.codec, packet.value().get());
        packet.value().reset();

        while (avcodec_receive_frame(context_.codec, frame.get()) == 0 && !stopRequested_) {
            // 3) декодер -> FLTP
            int outSamples = swr_get_out_samples(swrCtxIn.get(), frame->nb_samples);
            fltFrame.unref();
            fltFrame->format = AV_SAMPLE_FMT_FLTP;
            fltFrame->sample_rate = context_.codec->sample_rate;
            fltFrame->ch_layout = AV_CHANNEL_LAYOUT_STEREO;
            fltFrame->nb_samples = outSamples;
            av_frame_get_buffer(fltFrame.get(), 0);

            int converted = swr_convert(swrCtxIn.get(), fltFrame->data, outSamples,
                                        (const uint8_t**)frame->extended_data, frame->nb_samples);
            if (converted < 0) {
                char errbuf[AV_ERROR_MAX_STRING_SIZE];
                av_strerror(converted, errbuf, sizeof(errbuf));
                qDebug() << "swr_convert failed:" << errbuf;
                continue;
            }

            soundAmplification(fltFrame);

            if (frame->pts * av_q2d(timeBase) < seekTargetSec_) {
                continue;
            }

            pd.setSpeed(speed_.load());
            const float* inputData[2] = {
                reinterpret_cast<const float*>(fltFrame->data[0]),
                reinterpret_cast<const float*>(fltFrame->data[1])
            };
            pd.process(inputData, fltFrame->nb_samples);

            int avail = pd.available();
            while (avail > 0) {
                filteredFrame.unref();
                filteredFrame->format = AV_SAMPLE_FMT_FLTP;
                filteredFrame->sample_rate = context_.codec->sample_rate;
                filteredFrame->ch_layout = AV_CHANNEL_LAYOUT_STEREO;
                filteredFrame->nb_samples = avail;
                av_frame_get_buffer(filteredFrame.get(), 0);
                float* outputData[2] = {
                    reinterpret_cast<float*>(filteredFrame->data[0]),
                    reinterpret_cast<float*>(filteredFrame->data[1])
                };
                size_t retrieved = pd.retrieve(outputData, avail);

                int outSamples2 = swr_get_out_samples(swrCtxOut.get(), retrieved);
                int bufferSize = av_samples_get_buffer_size(nullptr, 2, outSamples2,
                                                             AV_SAMPLE_FMT_S16, 1);
                QByteArray pcm(bufferSize, 0);
                uint8_t *outBuf = reinterpret_cast<uint8_t*>(pcm.data());
                int converted = swr_convert(swrCtxOut.get(), &outBuf, outSamples2,
                                            (const uint8_t**)filteredFrame->data,
                                            retrieved);
                if (converted < 0) {
                    qDebug() << "[AudioDecoder] swr_convert(out) failed:" << converted;
                    // пропустить этот блок, не вызывать readData
                    continue; // или break, в зависимости от логики
                }
                int actual = av_samples_get_buffer_size(nullptr, 2, converted, AV_SAMPLE_FMT_S16, 1);
                if (actual <= 0 || actual > pcm.size()) {
                    qDebug() << "[AudioDecoder] actual invalid:" << actual << "pcm.size():" << pcm.size();
                    continue;
                }
                audioDevice_->readData(pcm, actual);
                outputSamplesWritten += retrieved;

                if (mediaClock_) {
                    auto drift = pd.getDriftMs();
                    double driftSec = drift / 1000.0; // drift в мс → секунды
                    const double audioTime = (static_cast<double>(outputSamplesWritten)
                                        - audioDevice_->bufferedFrames()) / context_.codec->sample_rate;
                    double correctedAudioTime = audioTime - driftSec;
                    mediaClock_->setAudioTime(seekTargetSec_ + speed_.load() * correctedAudioTime);
                }
                avail = pd.available();
            }
            frame.unref();
        }
    }

    qDebug() << "[AudioDecoder] завершён";
}

void AudioDecoder::soundAmplification(Frame &fltFrame)
{
    float smoothBoost = 1.0f;

    float peak = 0.f;
    for (int ch = 0; ch < 2; ++ch) {
        float* p = reinterpret_cast<float*>(fltFrame->data[ch]);
        for (int i = 0; i < fltFrame->nb_samples; ++i){
            peak = std::max(peak, std::fabs(p[i]));
        }
    }

    float targetBoost = 1.0f;
    if (peak >= 0.005f && peak > 1e-6f) {
        targetBoost = std::min(0.8f / peak, 20.0f);
    }
    // сглаживание: плавно подходим к targetBoost
    const float smooth = 0.85f;  // 0.7–0.95: меньше — быстрее реакция, больше — плавнее
    smoothBoost = smooth * smoothBoost + (1.f - smooth) * targetBoost;

    for (int ch = 0; ch < 2; ++ch) {
        float* p = reinterpret_cast<float*>(fltFrame->data[ch]);
        for (int i = 0; i < fltFrame->nb_samples; ++i) {
            float s = p[i] * smoothBoost;
            if (s > 0.95f){
                s = 0.95f;
            }
            if (s < -0.95f){
                s = -0.95f;
            }
            p[i] = s;
        }
    }
}
