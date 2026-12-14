#include "decoderworker.h"
#include <QDebug>

#include "managerdecoder.h"

#include "videodecoder.h"

DecoderWorker::DecoderWorker(QObject *parent) : QObject(parent)
{
}

DecoderWorker::~DecoderWorker()
{
    stop();
}

std::optional<double> DecoderWorker::durationVideo(const QString &filePath)
{
    QByteArray pathBytes = filePath.toUtf8();
    AVFormatContext* fmt_ctx = nullptr;
    if (avformat_open_input(&fmt_ctx, pathBytes.constData(), nullptr, nullptr) != 0) {
        qDebug() << "Не удалось открыть файл";
        return {};
    }

    if (avformat_find_stream_info(fmt_ctx, nullptr) < 0) {
        avformat_close_input(&fmt_ctx);
        qDebug() << "Не удалось получить информацию о потоках";
        return {};
    }

    int64_t duration_us;
    if (fmt_ctx->duration == AV_NOPTS_VALUE) {
        duration_us = 0;
    }
    else{
        duration_us = fmt_ctx->duration / AV_TIME_BASE;
    }
    avformat_close_input(&fmt_ctx);
    return duration_us;
}

std::optional<InfoVideo> DecoderWorker::open(const QString &filePath)
{
    QByteArray pathBytes = filePath.toUtf8();

    AVFormatContext *temp{};

    int ret = avformat_open_input(&temp, pathBytes.constData(), nullptr, nullptr);
    if (ret < 0) {
        char errbuf[AV_ERROR_MAX_STRING_SIZE];
        av_strerror(ret, errbuf, sizeof(errbuf));
        qDebug() << "avformat_open_input error:" << ret << errbuf;
        qDebug() << tr("Не удалось открыть файл:") << filePath;
        return {};
    }
    pFormatCtx_ = AVFormatContextPtr(temp, AVFormatInputDeleter{});


    // Получаем информацию о потоках
    if (avformat_find_stream_info(pFormatCtx_.get(), nullptr) < 0) {
        emit error("Не удалось получить информацию о потоках");
        finish();
        return {};
    }
    InfoVideo info;
    info.format = pFormatCtx_->iformat->name;
    info.duration_sec = pFormatCtx_->duration / AV_TIME_BASE;
    info.count_stream = pFormatCtx_->nb_streams;

    bool hasAudio{};
    bool hasVideo{};
    for (unsigned int i = 0; i < pFormatCtx_->nb_streams; i++) {
        AVStream *stream = pFormatCtx_->streams[i];
        AVCodecParameters *codecpar = stream->codecpar;
        if (stream->disposition & AV_DISPOSITION_ATTACHED_PIC) {
            coverStreamIndex_ = static_cast<int>(i);
            continue;
        }
        if(codecpar->codec_type == AVMEDIA_TYPE_VIDEO){
            hasVideo = true;
            info.videoCodec = avcodec_get_name(codecpar->codec_id);
            info.width = codecpar->width;
            info.height = codecpar->height;
        }
        else if(codecpar->codec_type == AVMEDIA_TYPE_AUDIO){
            hasAudio = true;
            info.audioCodec = avcodec_get_name(codecpar->codec_id);
            info.channels = codecpar->ch_layout.nb_channels;
            info.sample_rate = codecpar->sample_rate;
        }
    }
    detectMediaType_ = (hasAudio && hasVideo) ? 2 : hasAudio ? 0 : 1;
    return info;
}

QImage DecoderWorker::extractCoverArt()
{
    if(!pFormatCtx_){
        return {};
    }

    QImage coverImage;
    for (unsigned int i = 0; i < pFormatCtx_->nb_streams; ++i) {
        AVStream *stream = pFormatCtx_->streams[i];
        // Ищем поток с флагом "прикреплённое изображение"
        if (stream->disposition & AV_DISPOSITION_ATTACHED_PIC) {
            // stream->attached_pic содержит сжатые данные (JPEG/PNG)
            const AVPacket &pkt = stream->attached_pic;
            if (pkt.size > 0) {
                // Создаём QByteArray из сырых данных и загружаем в QImage
                QByteArray imageData(reinterpret_cast<const char*>(pkt.data), pkt.size);
                coverImage = QImage::fromData(imageData);
            }
            break; // Нашли первую обложку, выходим
        }
    }
    return coverImage;
}

std::optional<CodecFormat> DecoderWorker::createDecoders(VideoGLWidget *videoWidget)
{
    const auto videoIndex = av_find_best_stream(pFormatCtx_.get(), AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
    const auto audioIndex = av_find_best_stream(pFormatCtx_.get(), AVMEDIA_TYPE_AUDIO, -1, -1, nullptr, 0);

    managerDecoder_ = std::make_unique<ManagerDecoder>(videoIndex, audioIndex);
    const auto info = managerDecoder_->createDecoders(pFormatCtx_, videoWidget, detectMediaType_);
    if(managerDecoder_->getVideoDecoder()){
        connect(managerDecoder_->getVideoDecoder(), &VideoDecoder::frameReady, this,
                &DecoderWorker::frameReady, Qt::DirectConnection);
    }
    return info;
}

int DecoderWorker::getSecond() const
{
    return managerDecoder_->getTimeSec();
}

void DecoderWorker::pause()
{
    paused_ = true;
    qDebug() << "DecoderWorker - Pause";
    managerDecoder_->pause();
}

void DecoderWorker::resume()
{
    paused_ = false;
    managerDecoder_->resume();
}

void DecoderWorker::close()
{
    managerDecoder_->close();
    pFormatCtx_.reset();
}

float DecoderWorker::volume() const
{
    return managerDecoder_->volumeAudio();
}

void DecoderWorker::setVolume(float volume)
{
    managerDecoder_->setVolumeAudio(volume);
}

void DecoderWorker::setSpeed(double speed, double seconds)
{
    qDebug() << "[DecoderWorker::setSpeed]" << speed;
    managerDecoder_->setSpeed(speed);
    if(seconds > 0){
        seekTarget_ = seconds;
        seekRequested_ = true;
    }
}

void DecoderWorker::stop()
{
    stopPlayback();
    if(managerDecoder_){
        managerDecoder_->stop();
    }
    pFormatCtx_.reset();
}

void DecoderWorker::seek(double seconds)
{
    seekTarget_ = seconds;
    seekRequested_ = true;
}

void DecoderWorker::finish()
{
    emit finished();
    close();
}

void DecoderWorker::start()
{
    stopRequested_ = false;
    if(!managerDecoder_->start()){
        return;
    }

    while (!stopRequested_) {
        PacketPtr packetPtr;
        if (seekRequested_.exchange(false)) {
            managerDecoder_->barrierWait();

            double targetSec = seekTarget_.load();
            managerDecoder_->seekFlush(targetSec);
            // Перематываем все потоки к целевой позиции
            int64_t targetUs = static_cast<int64_t>(targetSec * AV_TIME_BASE);
            int ret = av_seek_frame(pFormatCtx_.get(), -1, targetUs, AVSEEK_FLAG_BACKWARD);
            if (ret < 0) {
                qDebug() << "av_seek_frame failed:" << ret;
            }
            managerDecoder_->clearQueue();

            if(paused_){
                managerDecoder_->resume();
            }
            managerDecoder_->barrierRelease();
            continue;
        }

        int ret = av_read_frame(pFormatCtx_.get(), packetPtr.get());
        if (ret < 0) {
//            char errbuf[AV_ERROR_MAX_STRING_SIZE];
//            av_strerror(ret, errbuf, sizeof(errbuf));
//            qDebug() << "av_read_frame error:" << ret << errbuf;
            // Конец файла — маркеры конца
            managerDecoder_->addBackPacket();
            continue;
        }
        const auto index = packetPtr->stream_index;
        if (index == coverStreamIndex_) {
            packetPtr.unref();
            continue;
        }
        managerDecoder_->addPacket(index, std::move(packetPtr));
    }
    qDebug() << "[DecoderWorker] завершён";
}
