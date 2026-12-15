#include "processordelegate.h"
#include "rubberbandprocessor.h"
#include "sonicprocessor.h"

ProcessorDelegate::ProcessorDelegate(ProcessorType type, int sampleRate, int channels)
    : currentType_(type)
{
    processor_ = createProcessor(type, sampleRate, channels);
}

std::unique_ptr<IProcessor> ProcessorDelegate::createProcessor(ProcessorType type,
                                                               int sampleRate,
                                                               int channels)
{
    switch (type){
        case ProcessorType::RubberBand:
            return std::make_unique<RubberBandProcessor>(sampleRate, channels);
        case ProcessorType::Sonic:
            return std::make_unique<SonicProcessor>(sampleRate, channels);
    }
    return nullptr;
}

void ProcessorDelegate::setSpeed(double speed)
{
    if (processor_){
        processor_->setSpeed(speed);
    }
}

void ProcessorDelegate::process(const float* const* input, size_t numSamples)
{
    if (processor_){
        processor_->process(input, numSamples);
    }
}

int ProcessorDelegate::available() const
{
    return processor_ ? processor_->available() : 0;
}

size_t ProcessorDelegate::retrieve(float* const* output, size_t numSamples)
{
    return processor_ ? processor_->retrieve(output, numSamples) : 0;
}

void ProcessorDelegate::reset(int sampleRate, int channels)
{
    if (processor_){
        processor_->reset(sampleRate, channels);
    }
    else {
        processor_ = createProcessor(currentType_, sampleRate, channels);
    }
}

void ProcessorDelegate::reset()
{
    if (processor_){
        processor_->reset();
    }
}

double ProcessorDelegate::getDriftMs()
{
    return processor_ ? processor_->getDriftMs() : 0;
}
