#include "sonicprocessor.h"

SonicProcessor::SonicProcessor(int sampleRate, int channels)
    : channels_(channels)
{
    // Создание потока Sonic
    stream_ = sonicCreateStream(sampleRate, channels);
}

SonicProcessor::~SonicProcessor()
{
    if (stream_) {
        sonicDestroyStream(stream_);
    }
}

void SonicProcessor::setSpeed(double speed)
{
    sonicSetSpeed(stream_, static_cast<float>(speed));
}

void SonicProcessor::process(const float* const* input, size_t numSamples)
{
    // Sonic не принимает напрямую массив указателей на несколько каналов
    // Нужно сначала объединить данные каналов в один непрерывный буфер (чередование)
    // Предполагая, что input[0] — левый канал, input[1] — правый канал (или моно)
    float* interleaved = new float[numSamples * channels_];
    for (size_t i = 0; i < numSamples; ++i) {
        for (int ch = 0; ch < channels_; ++ch) {
            interleaved[i * channels_ + ch] = input[ch][i];
        }
    }
    sonicWriteFloatToStream(stream_, interleaved, static_cast<int>(numSamples));

    delete[] interleaved;
}

int SonicProcessor::available() const
{
    return sonicSamplesAvailable(stream_);
}

size_t SonicProcessor::retrieve(float* const* output, size_t numSamples)
{
    // Сначала читаем из Sonic в буфер с чередованием
    float* interleaved = new float[numSamples * channels_];
    int samplesRead = sonicReadFloatFromStream(stream_, interleaved, static_cast<int>(numSamples));

    // Затем разделяем по каналам в выходной массив
    for (size_t i = 0; i < samplesRead; ++i) {
        for (int ch = 0; ch < channels_; ++ch) {
            output[ch][i] = interleaved[i * channels_ + ch];
        }
    }

    delete[] interleaved;
    return static_cast<size_t>(samplesRead);
}

void SonicProcessor::reset(int sampleRate, int channels)
{
    if (stream_) {
        sonicDestroyStream(stream_);
    }
    channels_ = channels;
    stream_ = sonicCreateStream(sampleRate, channels);
}
