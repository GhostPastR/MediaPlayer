#include "sonicprocessor.h"

#include <cstdio>
#include <cmath>
#include <vector>

SonicProcessor::SonicProcessor(int sampleRate, int channels)
    : channels_(channels)
{
    sampleRate_ = sampleRate;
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
    if (std::abs(speed - currentSpeed_) > 1e-6) {
        currentSpeed_ = speed;
        sonicSetSpeed(stream_, static_cast<float>(speed));
        totalInputSamples_ = 0;
        totalOutputSamples_ = 0;
        initialOffsetSamples_ = 0;
        offsetInitialized_ = false;
    }
}

void SonicProcessor::process(const float* const* input, size_t numSamples)
{
    // Sonic не принимает напрямую массив указателей на несколько каналов
    // Нужно сначала объединить данные каналов в один непрерывный буфер (чередование)
    // Предполагая, что input[0] — левый канал, input[1] — правый канал (или моно)
    std::vector<float> interleaved(numSamples * channels_);
    for (size_t i = 0; i < numSamples; ++i){
        for (int ch = 0; ch < channels_; ++ch){
            interleaved[i * channels_ + ch] = input[ch][i];
        }
    }

    sonicWriteFloatToStream(stream_, interleaved.data(), static_cast<int>(numSamples));
    totalInputSamples_ += static_cast<int64_t>(numSamples);
}

int SonicProcessor::available() const
{
    return sonicSamplesAvailable(stream_);
}

size_t SonicProcessor::retrieve(float* const* output, size_t numSamples)
{
    // Сначала читаем из Sonic в буфер с чередованием
    std::vector<float> interleaved(numSamples * channels_);
    int samplesRead = sonicReadFloatFromStream(stream_, interleaved.data(), static_cast<int>(numSamples));

    // Затем разделяем по каналам в выходной массив
    for (size_t i = 0; i < samplesRead; ++i) {
        for (int ch = 0; ch < channels_; ++ch) {
            output[ch][i] = interleaved[i * channels_ + ch];
        }
    }

    totalOutputSamples_ += samplesRead;
    return static_cast<size_t>(samplesRead);
}

void SonicProcessor::reset(int sampleRate, int channels)
{
    if (stream_) {
        sonicDestroyStream(stream_);
    }
    channels_ = channels;
    sampleRate_ = sampleRate;
    stream_ = sonicCreateStream(sampleRate, channels);
    totalInputSamples_ = 0;
    totalOutputSamples_ = 0;
}

void SonicProcessor::reset()
{
    totalInputSamples_ = 0;
    totalOutputSamples_ = 0;
    initialOffsetSamples_ = 0;
    offsetInitialized_ = false;
}

double SonicProcessor::getDriftMs()
{
    if (sampleRate_ <= 0){
        return 0.0;
    }
    return static_cast<double>(getDriftSamples()) * 1000.0 / sampleRate_;
}

int64_t SonicProcessor::getDriftSamples()
{
    if (currentSpeed_ <= 0.0){
        return 0;
    }
    int64_t rawDrift = totalOutputSamples_ - static_cast<int64_t>(totalInputSamples_ / currentSpeed_);
    if (!offsetInitialized_) {
        if (totalOutputSamples_ > 0) {
            initialOffsetSamples_ = rawDrift;
            offsetInitialized_ = true;
        }
        return 0;  // при первом вызове всегда возвращаем 0
    }
    return rawDrift - initialOffsetSamples_;
}
