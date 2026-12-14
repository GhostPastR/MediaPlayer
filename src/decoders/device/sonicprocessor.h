#ifndef SONICPROCESSOR_H
#define SONICPROCESSOR_H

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

private:
    sonicStream stream_;
    int channels_;
};

#endif // SONICPROCESSOR_H
