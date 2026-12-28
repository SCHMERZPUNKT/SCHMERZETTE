// Pure (JUCE-free) math of effects::Limiter: the envelope coefficients, the envelope follower and the static gain curve.
#pragma once
#include <cmath>

namespace schmerz::effects::limiter
{

// One-pole coefficient: exp(-2*pi*1000 / (sampleRate * timeMs)). Times below 0.001 ms give 0.
inline float coefficient (double sampleRate, float timeMs)
{
    if (timeMs < 0.001f)
        return 0.0f;
    return (float) std::exp ((-6283.185307179586 / sampleRate) / (double) timeMs);
}

// Peak envelope, one sample. Rising input uses the attack coefficient, falling input the release coefficient.
inline float envelopeStep (float input, float state, float attackCoef, float releaseCoef)
{
    const float coef = (input <= state) ? releaseCoef : attackCoef;
    return input + (state - input) * coef;
}

// Static gain: level >= threshold gives (level * invThreshold)^(inverseRatio - 1), otherwise 1.
// invThreshold = 1/threshold and inverseRatio = 1/ratio.
inline float staticGain (float level, float threshold, float invThreshold, float inverseRatio)
{
    return level >= threshold ? std::pow (level * invThreshold, inverseRatio - 1.0f) : 1.0f;
}

} // namespace schmerz::effects::limiter
