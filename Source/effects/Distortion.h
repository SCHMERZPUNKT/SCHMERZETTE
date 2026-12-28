// effects::Distortion: drive, tone, and type selection over the five shapers in distortion/Shapers.h.
// Base: engine::effects::eq::Equalizer. The tone EQ uses the inherited settings and filters.
#pragma once
#include "engine/effects/eq/Equalizer.h"
#include "distortion/Shapers.h"
#include <memory>
#include <vector>

namespace schmerz::effects
{
class Distortion final : public engine::effects::eq::Equalizer
{
public:
    // Creates drive (default 0), tone (default 0.5) and the type choice (default index 0).
    // Shaper vector order: Tube, Diode, SoftClip, Saturator, Downsample (matches the choice strings).
    void dspCreate() override;

    // Retargets the smoothed drive and tone, picks the shaper, and rebuilds the tone EQ when needed.
    void prepare() override;

    // Drive is one smoothed step, then the shaper, then the tone EQ.
    void dspProcess (juce::AudioBuffer<float>& buffer, const engine::ProcessorInfo& info) override;

    // Sets the smoothing steps, then prepares each tone filter.
    void dspAfterUpdateProcessSpec() override;

private:
    juce::AudioParameterFloat*  driveParam = nullptr;
    juce::AudioParameterFloat*  toneParam  = nullptr;
    juce::AudioParameterChoice* typeParam  = nullptr;

    juce::SmoothedValue<float> drive;
    juce::SmoothedValue<float> tone;
    int smoothingSteps = 0;             // set by the base class

    float appliedTone = 0.0f;           // tone value the EQ was last built for
    double appliedSampleRate = 0.0;     // sample rate the EQ was last built for
    int shaperIndex = 0;

    std::vector<std::unique_ptr<distortion::Shaper>> shapers;
};
} // namespace schmerz::effects
