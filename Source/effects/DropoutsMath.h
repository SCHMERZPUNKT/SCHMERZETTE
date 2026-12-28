// Dropouts: random, LFO-gated gain dips per channel. JUCE-free core.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace schmerz::effects::dropouts
{
inline constexpr float twoPi = 6.2831855f;

// 48-bit linear congruential generator, same constants as java.util.Random.
// Each draw yields a float in [0, 1): bits 16..47 of the state scaled by 2^-32.
struct Lcg48
{
    std::uint64_t state = 0;
    double next()
    {
        state = (state * 0x5DEECE66DULL + 0xBULL) & ((1ULL << 48) - 1);
        return (double) ((state >> 16) & 0xffffffffULL) * 2.3283064365386963e-10;
    }
};

struct Settings
{
    // Copy of the Dropouts amount parameter. It scales both the LFO rate and the dip depth.
    // The sample rate is passed separately.
    float amount    = 1.0f;
    float depth     = 0.0f;     // scales the dip depth in dB
    float threshold = 0.0f;     // probability that a wrap triggers a dip
    float smoothing = 0.0f;     // one-pole coefficient toward the target gain
};

// Per-channel state. Both vectors are sized to the channel count and start at 1.0.
struct State
{
    float phase = 0.0f;         // LFO phase
    Lcg48 rng;                  // random source for dip decisions
    std::vector<float> gain;    // current gain per channel
    std::vector<float> target;  // target gain per channel

    void reset (int numChannels)
    {
        gain.assign ((size_t) numChannels, 1.0f);
        target.assign ((size_t) numChannels, 1.0f);
    }
};

// Dip depth in dB for this block: min(amount * depth, -5), or 0 when amount is 0.
inline float dipDepthDb (const Settings& s)
{
    if (s.amount == 0.0f) return 0.0f;
    return std::min (s.amount * s.depth, -5.0f);
}

// Per-sample LFO increment: (amount * 20 / sampleRate) * 2*pi.
inline float lfoIncrement (const Settings& s, double sampleRate)
{
    return ((s.amount * 20.0f) / (float) sampleRate) * twoPi;
}

// Scalar path. Modifies the channels in place: channels[ch][n] is multiplied by the per-channel gain.
inline void process (State& st, const Settings& s, float* const* channels, int numChannels, int numSamples, double sampleRate)
{
    const float inc      = lfoIncrement (s, sampleRate);
    const float depthDb  = dipDepthDb (s);

    for (int n = 0; n < numSamples; ++n)
    {
        const float unwrapped = st.phase + inc;
        st.phase = (unwrapped > twoPi) ? unwrapped - twoPi : unwrapped;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            float& g = st.gain[(size_t) ch];
            float& t = st.target[(size_t) ch];

            // Candidate for a new dip: gain back at 1 and the LFO wrapped on this sample.
            const bool candidate = !(std::fabs (g - 1.0f) >= 1e-4f || unwrapped <= twoPi);
            bool dipped = false;
            if (candidate)
            {
                const float r1 = (float) std::min (st.rng.next(), 0.9999999);
                if (r1 < s.threshold)
                {
                    const float r2 = (float) st.rng.next();
                    const float dB = depthDb * r2;
                    t = (dB > -100.0f) ? std::pow (10.0f, dB * 0.05f) : 0.0f;
                    dipped = true;
                }
            }
            if (! dipped && std::fabs (g - t) < 1e-4f)
                t = 1.0f;

            g = g - (g - t) * s.smoothing;
            channels[ch][n] *= g;
        }
    }
}
} // namespace schmerz::effects::dropouts
