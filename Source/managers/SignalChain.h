// managers::SignalChain: builds the effect chain and its parameters.
// Base: engine::managers::EffectsChain (the chain itself is the top level).
// The tree and its gates are described on SignalChain::createChain in SignalChain.cpp.
#pragma once
#include "engine/managers/EffectsChain.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include "engine/services/ParametersTreeStateService.h"

namespace managers
{

class SignalChain : public engine::managers::EffectsChain
{
public:
    // Creates the six enable toggles (AudioParameterBool, default true) and the element tree.
    void createChain();

    // Enable toggles, indexed by key: 0 Enable Distortion, 1 Enable Dropouts, 2 Enable Noise,
    // 3 Enable wow/flutter, 4 Enable Cassette, 5 "D/O" (selector of the noise path choice).
    juce::AudioParameterBool* toggles[6] {};

    // "Resampler On/Off": selects between the normal path and the resampler path.
    // Defaults to false.
    juce::AudioParameterBool* resamplerToggle = nullptr;

protected:
    // Registers the Resampler toggle, builds the chain, then creates the elements.
    void onCreate (juce::AudioProcessor& processor) override
    {
        resamplerToggle = new juce::AudioParameterBool (juce::ParameterID (schmerz::ids::resamplerOnOff), schmerz::ids::resamplerOnOff, false);
        treeState->addProcessorParameter (resamplerToggle, nullptr);
        createChain();
        createElement (processor);
    }
};

} // namespace managers
