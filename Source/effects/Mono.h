// effects::Mono: stereo width with a smoothed amount. Scalar path only.
// Base: engine::effects::Base. Mono has no ProcessSpec, so it does not derive from Dsp.
#pragma once
#include "engine/effects/Base.h"
#include "effects/StereoMath.h"
#include "engine/services/ParametersTreeStateService.h"

namespace schmerz::effects
{
class Mono : public engine::effects::Base
{
public:
    // amount = 1 - monoParam (smoothed). monoParam 1 = mono, 0 = stereo.
    void prepare() override
    {
        amount.setTargetValue (1.0f - monoParam->get());
        amountValue = amount.getNextValue();
    }

    // Only channels 0 and 1 are touched, and only when there are two or more channels.
    void process (juce::AudioBuffer<float>& buffer, const engine::ProcessorInfo& info) override
    {
        if (info.numChannels < 2) return;
        auto* l = buffer.getWritePointer (0);
        auto* r = buffer.getWritePointer (1);
        for (int n = 0; n < buffer.getNumSamples(); ++n)
            mono::processPair (l[n], r[n], amountValue);
    }

protected:
    // Creates the "Mono" parameter, range 0..1, default 0.
    void onCreate (juce::AudioProcessor&) override
    {
        monoParam = new juce::AudioParameterFloat (juce::ParameterID ("Mono"), "Mono", 0.0f, 1.0f, 0.0f);
        treeState->addProcessorParameter (monoParam, nullptr);
    }

public:
    juce::AudioParameterFloat* monoParam = nullptr;   // raw parameter; 1 = mono, 0 = stereo
    juce::SmoothedValue<float> amount;
    float amountValue = 1.0f;
};
} // namespace schmerz::effects
