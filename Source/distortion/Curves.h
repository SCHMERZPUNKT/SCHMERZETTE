// Waveshaping curves for the distortion types. Pure per-sample math, no JUCE dependency,
// so it can be unit-tested on its own.
// `amount` is the drive value from the drive parameter (range 0..1, see effects::Distortion::dspProcess).
#pragma once
#include <algorithm>
#include <cmath>

namespace schmerz::distortion
{
// Positive half is linear below a small knee, then compresses; negative half always compresses.
// So the two halves differ only for small signals (|x| < knee); above the knee the curve is odd-symmetric.
inline float saturator (float x, float amount)
{
    const float k    = amount * 5.0f;
    const float knee = 3.0f / (2.0f * k + 5.0f);
    const float comp = (k + 1.0f) * x;

    if (x <= 0.0f)  return comp / (1.0f - k * x);              // = (k+1)x / (1 + k|x|)
    if (x >= knee)  return comp / (1.0f + k * x);
    return (2.0f * k / 5.0f + 1.0f) * x;                        // linear region
}

// Rational curve with a hard ceiling at +/-1.
inline float softClip (float x, float amount)
{
    const float k = amount * 2.0f;
    const float a = k + 1.0f;
    const float b = 1.0f - 0.2f * k;

    if (x > 0.0f)  return std::min (1.0f,  (a * x) / (b + x * k));
    return                std::max (-1.0f, (a * x) / (b - x * k));
}

// Shared form of Diode and Tube: y = (k+1)x / (1 + k|x|). Odd-symmetric, no hard clip.
inline float hyperbolic (float x, float k)
{
    return ((k + 1.0f) * x) / (1.0f + k * (x > 0.0f ? x : -x));
}

// Diode curve (k = amount * 20).
inline float diode (float x, float amount) { return hyperbolic (x, amount * 20.0f); }

// Tube curve (k = amount * 5). Identical to Diode apart from the scale.
inline float tube (float x, float amount)  { return hyperbolic (x, amount * 5.0f); }

} // namespace schmerz::distortion
