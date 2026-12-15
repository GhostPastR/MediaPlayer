#ifndef PROCESSORDELEGATE_H
#define PROCESSORDELEGATE_H

#include "IProcessor.h"
#include <memory>

enum class ProcessorType
{
    RubberBand,
    Sonic
};

class ProcessorDelegate : public IProcessor
{
public:
    ProcessorDelegate(ProcessorType type, int sampleRate, int channels);
    ~ProcessorDelegate() override = default;

    void setSpeed(double speed) override;
    void process(const float* const* input, size_t numSamples) override;
    int available() const override;
    size_t retrieve(float* const* output, size_t numSamples) override;
    void reset(int sampleRate, int channels) override;
    void reset() override;
    double getDriftMs() override;

private:
    std::unique_ptr<IProcessor> processor_;
    ProcessorType currentType_;

    std::unique_ptr<IProcessor> createProcessor(ProcessorType type,
                                                int sampleRate, int channels);
};

#endif // PROCESSORDELEGATE_H
