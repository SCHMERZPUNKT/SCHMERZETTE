// effects::Wobble: wow and flutter. The pure math lives in WobbleMath.h.
// Base: engine::effects::Dsp. The three Dsp hooks are overridden here.
#pragma once
#include "engine/effects/Dsp.h"
#include "effects/WobbleMath.h"
#include "engine/services/ParametersTreeStateService.h"
#include <vector>

namespace schmerz::effects
{
class Wobble final : public engine::effects::Dsp
{
public:
    // Creates four float parameters in this order: wow rate, wow depth, flutter rate, flutter depth.
    // Rates are used raw; depths are mapped into [lo, hi] in prepare().
    void dspCreate() override;

    void prepare() override;

    void dspAfterUpdateProcessSpec() override;

    void dspProcess (juce::AudioBuffer<float>& buffer, const engine::ProcessorInfo& info) override;

private:
    // Per-channel phases, smoothers and channel count.
    void resetWowFlutterArrays (int numChannels);

public:
    // Values filled in by the creator before dspCreate runs (from schmerz::specs in Parameters.h).
    struct FloatSpec { juce::String id; float min = 0.0f, max = 0.0f, def = 0.0f; };
    FloatSpec wowRateSpec;
    FloatSpec wowDepthSpec;
    FloatSpec flutterRateSpec;
    FloatSpec flutterDepthSpec;

private:

    // Parameters (AudioParameterFloat*). Owned by the parameter tree service.
    juce::AudioParameterFloat* wowRateParam = nullptr;
    juce::AudioParameterFloat* wowDepthParam = nullptr;
    juce::AudioParameterFloat* flutterRateParam = nullptr;
    juce::AudioParameterFloat* flutterDepthParam = nullptr;

    // Values computed in prepare(), used by dspProcess.
    float wowRateHz = 0.0f;
    float flutterRateHz = 0.0f;
    float wowDepthTarget = 0.0f;      // mapped into [wowDepthLo, wowDepthHi]
    float flutterDepthTarget = 0.0f;  // mapped into [flutterDepthLo, flutterDepthHi]

    // Depth ranges for the 0..1 depth parameters, and the depth smoothing time.
    // prepare() maps the 0..1 depth parameter into [lo, hi].
    float wowDepthLo = 0.001f, wowDepthHi = 0.2137f, flutterDepthLo = 0.001f, flutterDepthHi = 0.145f;
    float depthSmoothingSeconds = 0.05f;
    // Maximum delay in samples. dspProcess clamps the modulated delay to this value.
    int maxDelaySamples = 202202;

    int cachedChannels = -1;

    std::vector<float> wowPhase, flutterPhase;
    std::vector<juce::SmoothedValue<float>> wowDepthSmooth, flutterDepthSmooth;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> delay { 1 };
};
} // namespace schmerz::effects
