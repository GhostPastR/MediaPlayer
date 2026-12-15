#ifndef RUBBERBANDPROCESSOR_H
#define RUBBERBANDPROCESSOR_H

#include <memory>
#include "iprocessor.h"
#include <RubberBandStretcher.h>

class RubberBandProcessor : public IProcessor
{
public:
    RubberBandProcessor(int sampleRate, int channels);
    ~RubberBandProcessor();

    RubberBandProcessor(RubberBandProcessor&&) = default;
    RubberBandProcessor& operator=(RubberBandProcessor&&) = default;
    RubberBandProcessor(const RubberBandProcessor&) = delete;
    RubberBandProcessor& operator=(const RubberBandProcessor&) = delete;

    void setSpeed(double speed) override;
    void process(const float* const* input, size_t numSamples) override;
    int available() const override;
    size_t retrieve(float* const* output, size_t numSamples) override;
    void reset(int sampleRate, int channels) override;
    double getDriftMs() override;

private:
    std::unique_ptr<RubberBand::RubberBandStretcher> stretcher_;
};

#endif // RUBBERBANDPROCESSOR_H
