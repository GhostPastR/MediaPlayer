#include "managerdecoder.h"

#include "videodecoder.h"
#include "audiodecoder.h"
#include "struct/mediaclock.h"
#include "struct/barrier.h"

#include <QDebug>

constexpr std::size_t countThread = 2;
constexpr int countPacket = 10;

ManagerDecoder::ManagerDecoder(int videoIndex, int audioIndex)
    : videoIndex_(videoIndex), audioIndex_(audioIndex)
{

}

ManagerDecoder::~ManagerDecoder()
{
    stop();
}

VideoDecoder *ManagerDecoder::getVideoDecoder() const
{
    return videoDecoder_;
}

AudioDecoder *ManagerDecoder::getAudioDecoder() const
{
    return audioDecoder_;
}

int ManagerDecoder::getVideoIndex() const
{
    return videoIndex_;
}

int ManagerDecoder::getAudioIndex() const
{
    return audioIndex_;
}

std::optional<CodecFormat> ManagerDecoder::createDecoders(AVFormatContextPtr formatContext,
                                                          VideoGLWidget *videoWidget, int detectMediaType)
{
    videoQueue_ = std::make_shared<PacketQueue>(countPacket);
    audioQueue_ = std::make_shared<PacketQueue>(countPacket);

    mediaClock_ = std::make_shared<MediaClock>();
    barrier_ = std::make_shared<Barrier>(countThread);

    videoDecoder_ = new VideoDecoder(formatContext, videoWidget, videoQueue_, mediaClock_, barrier_);
    if(!videoDecoder_->createContext(videoIndex_)){
        qDebug() << "Error create video context";
    }
    audioDecoder_ = new AudioDecoder(formatContext, audioQueue_, mediaClock_, barrier_);
    audioDecoder_->setDetectMediaType(detectMediaType);
    return audioDecoder_->createContext(audioIndex_);
}

bool ManagerDecoder::start()
{
    if(!videoDecoder_){
        qDebug() << "Error videoDecoder_ DecoderWorker::start";
        return false;
    }
    if(!audioDecoder_){
        qDebug() << "Error audioDecoder_ DecoderWorker::start";
        return false;
    }

    videoDecoder_->start();
    audioDecoder_->start();
    return true;
}

void ManagerDecoder::stop()
{
    if(videoDecoder_){
        videoDecoder_->stop();
        videoDecoder_->wait();
    }
    delete videoDecoder_;
    videoDecoder_ = nullptr;

    if(audioDecoder_){
        audioDecoder_->stop();
        audioDecoder_->wait();
    }
    delete audioDecoder_;
    audioDecoder_ = nullptr;
}

void ManagerDecoder::pause()
{
    if(videoDecoder_){
        videoDecoder_->pause();
    }
    if(audioDecoder_){
        audioDecoder_->pause();
    }
    if(mediaClock_){
        mediaClock_->pause();
    }
}

void ManagerDecoder::resume()
{
    if(videoDecoder_){
        videoDecoder_->resume();
    }
    if(audioDecoder_){
        audioDecoder_->resume();
    }
    if(mediaClock_){
        mediaClock_->resume();
    }
}

void ManagerDecoder::close()
{
    if(videoDecoder_){
        videoDecoder_->stop();
    }
    if(audioDecoder_){
        audioDecoder_->stop();
    }
}

float ManagerDecoder::volumeAudio() const
{
    if(audioDecoder_){
        return audioDecoder_->volume();
    }
    return {};
}

void ManagerDecoder::setVolumeAudio(float volume)
{
    if(audioDecoder_){
        audioDecoder_->setVolume(volume);
    }
}

int ManagerDecoder::getTimeSec() const
{
    if(mediaClock_){
        return mediaClock_->getReferenceTime();
    }
    return 0;
}

void ManagerDecoder::setSpeed(double speed)
{
    if(audioDecoder_){
        audioDecoder_->setSpeed(speed);
    }
    if(mediaClock_){
        mediaClock_->setSpeed(speed);
    }
}

void ManagerDecoder::seekFlush(double seconds)
{
    if(videoDecoder_){
        videoDecoder_->seekFlush(seconds);
    }
    if(audioDecoder_){
        audioDecoder_->seekFlush(seconds);
    }
}

void ManagerDecoder::clearQueue()
{
    videoQueue_->clear();
    audioQueue_->clear();
}

void ManagerDecoder::addBackPacket()
{
    videoQueue_->push(PacketPtr(nullptr));
    audioQueue_->push(PacketPtr(nullptr));
}

void ManagerDecoder::addPacket(int indexStream, PacketPtr packet)
{
    if (indexStream == videoIndex_) {
        videoQueue_->push(std::move(packet));
    }
    else if (indexStream == audioIndex_) {
        audioQueue_->push(std::move(packet));
    }
    else {
        packet.unref();
    }
}

void ManagerDecoder::barrierWait()
{
    barrier_->pause_and_wait();
}

void ManagerDecoder::barrierRelease()
{
    barrier_->release();
}
