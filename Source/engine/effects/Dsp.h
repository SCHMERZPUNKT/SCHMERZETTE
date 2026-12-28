// engine::effects::Dsp: leaf effect with a juce::dsp::ProcessSpec and a template-method
// process() that lets subclasses hook the work (dspCreate, dspProcess, dspAfterUpdateProcessSpec).
// The ProcessSpec holds the sample rate, the maximum block size and the channel count.
#pragma once

#include "Base.h"
#include <juce_dsp/juce_dsp.h>

namespace engine::effects
{

class Dsp : public Base
{
public:
    // When the sample rate or channel count changed, updates the spec and calls dspAfterUpdateProcessSpec.
    // Then calls dspProcess.
    void process (juce::AudioBuffer<float>& buffer, const ProcessorInfo& info) override;

    // Stores the sample rate and maximum block size, then calls dspAfterUpdateProcessSpec.
    // Returns the block size unchanged.
    unsigned int prepareToPlay (double sampleRate, unsigned int blockSize) override;

    // Sets the maximum block size to 4096, updates the spec from the processor, then calls dspCreate.
    void createElement (juce::AudioProcessor& processor);

    // Stores the sample rate and channel count in the spec.
    void updateProcessSpec (double sampleRate, unsigned int numChannels);

    // True if the sample rate differs; otherwise true only when numChannels differs.
    bool dspCheckUpdateRequired (double sampleRate, unsigned int numChannels) const;

protected:
    // Creating an effect creates its parameters.
    void onCreate (juce::AudioProcessor& processor) override { createElement (processor); }

    // Hooks implemented by subclasses.
    virtual void dspCreate() = 0;
    // The AudioBuffer is passed through; subclasses may read the channel pointers from ProcessorInfo instead.
    virtual void dspProcess (juce::AudioBuffer<float>& buffer,
                             const ProcessorInfo& info) = 0;
    virtual void dspAfterUpdateProcessSpec() = 0;

    juce::dsp::ProcessSpec spec {};   // sampleRate, maximumBlockSize, numChannels
};

} // namespace engine::effects
