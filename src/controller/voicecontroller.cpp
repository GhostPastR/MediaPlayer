#include "voicecontroller.h"

#include <QAudioInput>
#include <QAudioFormat>
#include <QIODevice>
#include <QDebug>

#include <vosk_api.h>

VoiceController::VoiceController(const QString& modelPath, QObject* parent)
    : QObject(parent)
{
    model_ = vosk_model_new(modelPath.toUtf8().constData());
    if (!model_) {
        qWarning() << "Vosk model load failed";
        return;
    }
    recognizer_ = vosk_recognizer_new(model_, 16000.0f);
    vosk_set_log_level(-1);
}

VoiceController::~VoiceController()
{
    if (recognizer_){
        vosk_recognizer_free(recognizer_);
    }
    if (model_){
        vosk_model_free(model_);
    }
}

void VoiceController::start()
{
    if(!recognizer_){
        return;
    }
    QAudioFormat format;
    format.setSampleRate(16000);
    format.setChannelCount(1);
    format.setSampleSize(16);
    format.setCodec("audio/pcm");
    format.setByteOrder(QAudioFormat::LittleEndian);
    format.setSampleType(QAudioFormat::SignedInt);

    QAudioDeviceInfo info = QAudioDeviceInfo::defaultInputDevice();
    if (!info.isFormatSupported(format)) {
        qWarning() << "Audio format not supported";
        return;
    }

    audioInput_ = new QAudioInput(info, format, this);
    QIODevice* io = audioInput_->start();
    connect(io, &QIODevice::readyRead, this, &VoiceController::onAudioReady);
}

void VoiceController::setCommand(std::function<void (const QString)> func)
{
    func_ = func;
}

void VoiceController::onAudioReady()
{
    QIODevice* io = qobject_cast<QIODevice*>(sender());
    if (!io){
        return;
    }

    QByteArray data = io->readAll(); // 16-bit PCM
    if (data.isEmpty()){
        return;
    }

    int result = vosk_recognizer_accept_waveform(recognizer_,
                                                 data.constData(), data.size());

    if (result == 1) {
        QString text = QString::fromUtf8(vosk_recognizer_result(recognizer_));
        if(func_){
            func_(text);
        }
    }
//    else {
//        QString partial = QString::fromUtf8(vosk_recognizer_partial_result(recognizer_));
//        qDebug() << "partial:" << partial;
//    }
}
