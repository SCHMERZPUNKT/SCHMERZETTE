// effects::Quality: a bandwidth control. Parameter "Quality" (0..1, default 1) drives eq::QualityPreset.
// Base: engine::effects::eq::Equalizer.
#pragma once
#include "engine/effects/eq/Equalizer.h"
#include "Parameters.h"
#include "effects/EqPresets.h"
#include "engine/services/ParametersTreeStateService.h"

namespace schmerz::effects
{
class Quality final : public engine::effects::eq::Equalizer
{
public:
    // Registers the "Quality" parameter (range 0..1, default 1) and uses a QualityPreset as the settings.
    void dspCreate() override
    {
        const auto& q = schmerz::specs::quality;
        qualityParam = new juce::AudioParameterFloat (juce::ParameterID (q.id), q.id, q.min, q.max, q.defaultValue);
        treeState->addProcessorParameter (qualityParam, nullptr);
        settings = std::make_shared<presets::QualityPreset>();
    }

    // Recomputes the bands when the quality or the sample rate changed.
    void prepare() override
    {
        const float q = qualityParam->get();
        if ((q != appliedQuality || spec.sampleRate != appliedSampleRate) && spec.sampleRate > 0.0)
        {
            settings->changeBandValues ({ q, (float) spec.sampleRate });
            updateBands (settings->bands);
            appliedQuality = q;
            appliedSampleRate = spec.sampleRate;
        }
    }

private:
    juce::AudioParameterFloat* qualityParam = nullptr;
    float  appliedQuality = -1.0f;                       // last quality the bands were built for; -1 forces the first update
    double appliedSampleRate = 0.0;
};
} // namespace schmerz::effects
