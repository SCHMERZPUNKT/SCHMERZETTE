#include "Dsp.h"

namespace engine::effects
{

void Dsp::process (juce::AudioBuffer<float>& buffer, const ProcessorInfo& info)
{
    if (dspCheckUpdateRequired (info.sampleRate, info.numChannels))
    {
        updateProcessSpec (info.sampleRate, info.numChannels);
        dspAfterUpdateProcessSpec();
    }

    dspProcess (buffer, info);
}

unsigned int Dsp::prepareToPlay (double sampleRate, unsigned int blockSize)
{
    spec.sampleRate       = sampleRate;
    spec.maximumBlockSize = blockSize;
    dspAfterUpdateProcessSpec();
    return blockSize;
}

void Dsp::createElement (juce::AudioProcessor& processor)
{
    spec.maximumBlockSize = 0x1000;
    updateProcessSpec (processor.getSampleRate(),
                       (unsigned int) processor.getTotalNumInputChannels());
    dspCreate();
}

void Dsp::updateProcessSpec (double sampleRate, unsigned int numChannels)
{
    spec.sampleRate  = sampleRate;
    spec.numChannels = numChannels;
}

bool Dsp::dspCheckUpdateRequired (double sampleRate, unsigned int numChannels) const
{
    if (spec.sampleRate == sampleRate)
        return spec.numChannels != numChannels;
    return true;
}

} // namespace engine::effects
