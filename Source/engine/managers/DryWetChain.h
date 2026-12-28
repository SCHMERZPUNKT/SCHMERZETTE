// engine::managers::DryWetChain: runs its children in place on the block and mixes the result with the
// block as it was before the children ran (the dry signal).
//
// Per block:
//   1. mixer.pushDrySamples(input)        dry copy of the block, before any child runs
//   2. EffectsChain::process(buffer)      children process the buffer in place
//   3. mixer.mixWetSamples(buffer)        buffer = buffer * wetVolume + dry * dryVolume
//
// Mix law (juce::dsp::DryWetMixingRule::linear):
//   wet = mix, dry = 1 - mix, with mix = clamp(parameter, 0, 1). Both gains ramp linearly over 0.05 s.
//   The parameter range is 0..1 with a default of 1.0 (fully wet).
//
// The wet-latency value is always 0, so the dry delay line has no delay and the dry copy is exact.
#pragma once

#include "EffectsChain.h"
#include "engine/services/ParametersTreeStateService.h"
#include <juce_dsp/juce_dsp.h>
#include <memory>

namespace engine::managers
{

class DryWetChain : public EffectsChain
{
public:
    // parameterId is also the id of the dry/wet parameter.
    explicit DryWetChain (juce::String parameterId = {}) : parameterId (std::move (parameterId)) {}

    // Sets the spec's sample rate, prepares the mixer if the channel count is known, then prepares the children.
    unsigned int prepareToPlay (double sampleRate, unsigned int blockSize) override
    {
        spec.sampleRate = sampleRate;
        if (spec.numChannels > 0)
            mixer.prepare (spec);
        return EffectsChain::prepareToPlay (sampleRate, blockSize);
    }

    void process (juce::AudioBuffer<float>& buffer, const ProcessorInfo& info) override
    {
        if (! juce::approximatelyEqual (info.sampleRate, spec.sampleRate) || info.numChannels != spec.numChannels)
        {
            spec.sampleRate  = info.sampleRate;
            spec.numChannels = info.numChannels;
            mixer.prepare (spec);
        }

        mixer.setWetMixProportion (wetMix());
        mixer.pushDrySamples (juce::dsp::AudioBlock<float> (buffer));
        EffectsChain::process (buffer, info);
        mixer.mixWetSamples (juce::dsp::AudioBlock<float> (buffer));
    }

    // Dry/wet parameter (AudioParameterFloat, range 0..1). Null before createElement, which means fully wet.
    const juce::AudioProcessorParameter* mixParam = nullptr;

protected:
    // Sets up the dry/wet parameter, the sample rate, the channel count and the maximum block size,
    // then creates the children.
    void onCreate (juce::AudioProcessor& processor) override
    {
        initParam();
        spec.sampleRate       = processor.getSampleRate();
        spec.maximumBlockSize = 0x1000;
        spec.numChannels      = (unsigned int) processor.getTotalNumInputChannels();
        EffectsChain::createElement (processor);
    }

    // Creates the dry/wet parameter: range 0..1, default 1.0.
    void initParam()
    {
        auto* p = new juce::AudioParameterFloat (juce::ParameterID (parameterId), parameterId, 0.0f, 1.0f, 1.0f);
        mixParam = p;
        treeState->addProcessorParameter (p, nullptr);   // the tree state takes ownership
    }
private:
    float wetMix() const
    {
        const float value = mixParam != nullptr ? mixParam->getValue() : 1.0f;
        return juce::jlimit (0.0f, 1.0f, value);
    }

    juce::String                                  parameterId;

    juce::dsp::ProcessSpec spec { 44100.0, 0x1000, 0 };
    juce::dsp::DryWetMixer<float> mixer { 0x1000 };
};

} // namespace engine::managers
