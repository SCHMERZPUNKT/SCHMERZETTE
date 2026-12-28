// effects::Dropouts: random LFO-gated gain dips. Parameter "Amount" (0..1, default 0).
// Base: engine::effects::Base. The DSP math and the state layout are in effects/DropoutsMath.h.
#pragma once
#include "engine/effects/Base.h"
#include "effects/DropoutsMath.h"
#include "Parameters.h"
#include "engine/services/ParametersTreeStateService.h"

namespace schmerz::effects
{
class Dropouts final : public engine::effects::Base
{
public:
    Dropouts()
    {
        // Fixed dip settings: depth -10 dB, threshold 0.075, smoothing 0.002.
        settings.depth = -10.0f;
        settings.threshold = 0.075f;
        settings.smoothing = 0.002f;
    }

    // Copies the raw amount parameter into the settings.
    void prepare() override
    {
        settings.amount = amountParam->get();
    }

    // Per-channel gain in place. Channel state is resized when the channel count changes.
    void process (juce::AudioBuffer<float>& buffer, const engine::ProcessorInfo& info) override
    {
        const int numChannels = std::min ((int) info.numChannels, buffer.getNumChannels());
        if (numChannels != (int) state.gain.size())
            state.reset (numChannels);
        dropouts::process (state, settings, buffer.getArrayOfWritePointers(), numChannels, info.numSamples, info.sampleRate);
    }

protected:
    // Creates the "Amount" parameter, range 0..1, default 0.
    void onCreate (juce::AudioProcessor&) override
    {
        const auto& a = schmerz::specs::dropoutsAmount;
        amountParam = new juce::AudioParameterFloat (juce::ParameterID (a.id), a.id, a.min, a.max, a.defaultValue);
        treeState->addProcessorParameter (amountParam, nullptr);
    }

public:
    juce::AudioParameterFloat* amountParam = nullptr;
    dropouts::Settings settings;
    dropouts::State    state;
};
} // namespace schmerz::effects
