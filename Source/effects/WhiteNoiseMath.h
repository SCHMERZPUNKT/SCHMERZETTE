// WhiteNoise: Gaussian noise source and per-block envelope. JUCE-free.
#pragma once
#include "effects/DropoutsMath.h"
#include <algorithm>
#include <cmath>

namespace schmerz::effects::noise
{
inline constexpr double fallSeconds = 1.0;     // decay length in seconds
inline constexpr double riseSeconds = 0.05;    // attack length in seconds
inline constexpr float  silenceDb   = -100.0f; // a block at or below this level counts as silence

// The block has signal when its peak is above the silence threshold. Peak 0 is silence.
inline bool hasSignal (float peak)
{
    return peak > 0.0f && 20.0f * std::log10 (peak) > silenceDb;
}

// Envelope state: the current level, the fall and rise step counts, and whether the ramp has been armed.
// Steps are in blocks, not samples. The ramp steps are computed when the envelope changes state.
struct Envelope
{
    float level = 0.0f;
    int   fallSteps = 0;
    int   riseSteps = 0;
    bool  armed = false;

    // target = 2 * volume (doubled again for noise type IV). Returns the level used for this block.
    // A level <= 0 means no noise.
    // Step counts are clamped to at least 1.
    float update (bool signal, float target, double sampleRate, int numSamples)
    {
        const double blockLen = (double) std::max (1, numSamples);
        if (! signal)
        {
            if (armed)
            {
                fallSteps = std::max (1, (int) (sampleRate * fallSeconds / blockLen));
                armed = false;
            }
            if (level > 0.0f)
                level = level - target / (float) fallSteps;
            return level;
        }

        if (! armed)
        {
            riseSteps = std::max (1, (int) (sampleRate * riseSeconds / blockLen));
            armed = true;
            if (target > level)
                level = level + target / (float) riseSteps;
        }
        else if (level < target)
        {
            level = level + target / (float) riseSteps;
        }
        else
        {
            level = target;   // armed and at or above target: snap down to the target
        }
        return level;
    }
};

// Uniform float in [0, 0.9999999].
inline float uniform (dropouts::Lcg48& rng)
{
    return std::min ((float) rng.next(), 0.9999999f);
}

// Writes numSamples of level * (g - 0.5), where g is a standard normal from the Marsaglia polar method
// (x, y uniform in [-1, 1), retried while x^2 + y^2 >= 1; g = x * sqrt(-2 ln s / s)). The RNG state carries on.
inline void fillNoise (dropouts::Lcg48& rng, float level, float* out, int numSamples)
{
    for (int n = 0; n < numSamples; ++n)
    {
        float x = 0.0f, s = 0.0f;
        do
        {
            x = uniform (rng) * 2.0f - 1.0f;
            const float y = uniform (rng) * 2.0f - 1.0f;
            s = x * x + y * y;
        } while (s >= 1.0f);
        out[n] = level * (-0.5f + x * std::sqrt (-2.0f * std::log (s) / s));
    }
}
} // namespace schmerz::effects::noise
