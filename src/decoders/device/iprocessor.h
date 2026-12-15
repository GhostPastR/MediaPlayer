#ifndef IPROCESSOR_H
#define IPROCESSOR_H

#include <cstring>

class IProcessor
{
public:
    IProcessor() = default;
    virtual ~IProcessor() = default;

    IProcessor(IProcessor&&) = default;
    IProcessor& operator=(IProcessor&&) = default;
    IProcessor(const IProcessor&) = delete;
    IProcessor& operator=(const IProcessor&) = delete;

    virtual void setSpeed(double speed) = 0;
    virtual void process(const float* const* input, size_t numSamples) = 0;
    virtual int available() const = 0;
    virtual size_t retrieve(float* const* output, size_t numSamples) = 0;
    virtual void reset(){}
    virtual void reset(int sampleRate, int channels) = 0;
    virtual double getDriftMs() = 0;
};

#endif // IPROCESSOR_H
