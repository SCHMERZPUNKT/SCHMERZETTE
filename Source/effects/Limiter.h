// effects::Limiter: a peak limiter. Base: engine::effects::Dsp. Ungated; it has no host parameter.
// The threshold is -8 dB, the ratio 4:1, attack 10 ms and release 300 ms. The detector is a peak envelope
// follower with a static gain curve (not juce::dsp::Compressor).
#pragma once
#include "engine/effects/Dsp.h"
#include "effects/LimiterMath.h"
#include <vector>

namespace schmerz::effects
{
class Limiter final : public engine::effects::Dsp
{
public:
    void dspCreate() override {}   // no parameter; the constants are the members below

    // Computes both coefficients from the sample rate, and sizes one envelope per channel.
    void dspAfterUpdateProcessSpec() override
    {
        attackCoef  = limiter::coefficient (spec.sampleRate, attackMs);
        releaseCoef = limiter::coefficient (spec.sampleRate, releaseMs);
        if (envelope.size() < spec.numChannels)
            envelope.resize (spec.numChannels, 0.0f);
    }

    // Per channel, per sample: update the envelope, then apply the static gain to the sample.
    void dspProcess (juce::AudioBuffer<float>& buffer, const engine::ProcessorInfo&) override
    {
        const int numChannels = buffer.getNumChannels();
        const int numSamples  = buffer.getNumSamples();
        if (envelope.size() < (size_t) numChannels)
            envelope.resize ((size_t) numChannels, 0.0f);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* x = buffer.getWritePointer (ch);
            float state = envelope[(size_t) ch];
            for (int n = 0; n < numSamples; ++n)
            {
                state = limiter::envelopeStep (std::abs (x[n]), state, attackCoef, releaseCoef);
                x[n] *= limiter::staticGain (state, thresholdLinear, invThresholdLinear, inverseRatio);
            }
            envelope[(size_t) ch] = state;
        }
    }

private:
    static constexpr float attackMs = 10.0f;
    static constexpr float releaseMs = 300.0f;
    const float thresholdLinear    = 0.39810717f;   // exp10(-8 / 20)
    const float invThresholdLinear = 1.0f / 0.39810717f;
    const float inverseRatio       = 0.25f;         // ratio 4
    float attackCoef  = 0.0f;
    float releaseCoef = 0.0f;
    std::vector<float> envelope;                    // one state per channel
};
} // namespace schmerz::effects
