// effects::Gain: a dB parameter driving a smoothed linear gain.
// Base: engine::effects::Dsp (dspCreate, dspProcess and dspAfterUpdateProcessSpec are its hooks).
// The left/right volume bookkeeping is not implemented.
#pragma once
#include "engine/effects/Dsp.h"
#include "engine/services/ParametersTreeStateService.h"
#include "effects/LabelMath.h"
#include <cmath>
#include <functional>

namespace schmerz::effects
{
class Gain : public engine::effects::Dsp
{
public:
    // Registers the dB parameter. The creator sets paramName, the range, the default and valueToString first.
    void dspCreate() override
    {
        // Text: the creator's valueToString if set, else the default gain label.
        std::function<juce::String (float, int)> text = valueToString;
        if (! text)
        {
            const float lo = rangeMin;
            text = [lo] (float v, int) { return juce::String (schmerz::effects::labels::gainDb (v, lo)); };
        }
        auto* p = new juce::AudioParameterFloat (juce::ParameterID (paramName), paramName,
                                                 juce::NormalisableRange<float> (rangeMin, rangeMax, 0.0f, rangeSkew, false),
                                                 defaultValue,
                                                 juce::AudioParameterFloatAttributes().withStringFromValueFunction (text));
        gainParam = p;
        treeState->addProcessorParameter (p, nullptr);

        // Number of samples between gain updates, from the update interval in ms.
        // TODO: the volume ramp reset is not implemented yet.
        if (rampSeconds != 0.04)
            rampSeconds = 0.04;
        updateIntervalSamples = (int) ((float) updateIntervalMs * 0.001f * (float) spec.sampleRate);
    }

    // dB value to linear gain. Values at or below -100 dB are silent.
    void prepare() override
    {
        const float db = gainParam->get();
        const float linear = (-100.0f < db) ? std::pow (10.0f, db * 0.05f) : 0.0f;
        volume.setTargetValue (linear);
    }

    // Ramp length from the base's ramp time, in seconds.
    void dspAfterUpdateProcessSpec() override
    {
        if (spec.sampleRate > 0.0)
        {
            volume.reset ((int) (spec.sampleRate * rampSeconds));
            volume.setCurrentAndTargetValue (volume.getTargetValue());
        }
        // TODO: the update countdown based on updateIntervalSamples is not implemented yet.
    }

    // Applies the smoothed gain to every sample.
    void dspProcess (juce::AudioBuffer<float>& buffer, const engine::ProcessorInfo&) override
    {
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            auto* d = buffer.getWritePointer (ch);
            for (int n = 0; n < buffer.getNumSamples(); ++n)
                d[n] *= volume.getNextValue();
        }
    }

    // Fields the creator sets before dspCreate. Defaults: 0 dB, range -40..+15 dB, skew 2.0.
    juce::String paramName;                                        // parameter id and display name
    float defaultValue = 0.0f;                                     // dB default
    float rangeMin = -40.0f, rangeMax = 15.0f;                     // dB range
    float rangeSkew = 2.0f;                                        // skew
    std::function<juce::String (float, int)> valueToString;        // text; empty = labels::gainDb
    int updateIntervalMs = 0;                                      // update interval in ms, set by the creator
    int updateIntervalSamples = 0;                                 // set in dspCreate

    juce::AudioParameterFloat* gainParam = nullptr;   // dB
    juce::SmoothedValue<float> volume;                // linear gain with ramp
    double rampSeconds = 0.04;                        // ramp length in seconds (forced to 0.04 in dspCreate)
};
} // namespace schmerz::effects
