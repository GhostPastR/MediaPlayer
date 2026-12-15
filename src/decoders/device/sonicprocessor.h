#ifndef SONICPROCESSOR_H
#define SONICPROCESSOR_H

#include <cstdint>
#include <sonic.h>
#include "iprocessor.h"

class SonicProcessor : public IProcessor
{
public:
    SonicProcessor(int sampleRate, int channels);
    ~SonicProcessor();
    SonicProcessor(const SonicProcessor&) = delete;
    SonicProcessor& operator=(const SonicProcessor&) = delete;

    void setSpeed(double speed) override;
    void process(const float* const* input, size_t numSamples) override;
    int available() const override;
    size_t retrieve(float* const* output, size_t numSamples) override;
    void reset(int sampleRate, int channels) override;
    void reset() override;
    double getDriftMs() override;

private:
    sonicStream stream_;
    int channels_{};

    int sampleRate_{};              // нужен для расчёта порога
    double currentSpeed_{1.0};      // хранить текущую скорость
    int64_t totalInputSamples_{};   // всего записано в Sonic
    int64_t totalOutputSamples_{};  // всего прочитано из Sonic
    int64_t initialOffsetSamples_{};
    bool offsetInitialized_{};

    int64_t getDriftSamples();
};

#endif // SONICPROCESSOR_H
