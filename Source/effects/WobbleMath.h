// Pure math for effects::Wobble (wow and flutter). JUCE-free so it can be tested on its own.
#pragma once
#include <cmath>

namespace schmerz::effects::wobble
{
// Constants used by the wow/flutter delay modulation.
inline constexpr float centerSamples     = 350.0f;   // fixed 350-sample base delay at any sample rate
inline constexpr float wowSwingPerDepth  = 1000.0f;  // wow swing in samples per unit depth
inline constexpr float flutterSwingPerDepth = -230.0f; // flutter swing in samples per unit depth (sign kept)
inline constexpr float twoPi             = 6.2831855f;

// Phase increment per sample (radians). rateHz is the raw rate parameter.
inline float phaseIncrement (float rateHz, double sampleRate)
{
    return (rateHz * twoPi) / static_cast<float> (sampleRate);
}

// Wrap a phase back into [0, 2*pi).
// Wraps a phase into [0, 2 pi). A phase that is not finite (a zero or bad sample rate) restarts at 0, and a huge one is wrapped with
// fmod, because subtracting 2 pi from a very large float changes nothing and the loop would never end.
inline float wrapPhase (float p)
{
    if (! std::isfinite (p)) return 0.0f;
    if (p >= 64.0f * twoPi) return std::fmod (p, twoPi);
    while (p >= twoPi) p -= twoPi;
    return p;
}

// Delay in samples for one sample of the modulated delay line.
//   wowDepth, flutterDepth: smoothed depths
//   wowPhase, flutterPhase: phases after this sample's increment
// The wow term is one-sided (1 + sin), so it never goes negative; the flutter term is signed.
inline float delaySamples (float wowDepth, float flutterDepth, float wowPhase, float flutterPhase)
{
    return centerSamples
         + wowSwingPerDepth * wowDepth * (1.0f + std::sin (wowPhase))
         + flutterSwingPerDepth * flutterDepth * std::sin (flutterPhase);
}

// Cubic (Lagrange, 4-point) read at fractional position t in [0, 3] between p0..p3.
// Same interpolation as JUCE's DelayLineInterpolationTypes::Lagrange3rd:
// t=0 gives p0, t=1 p1, t=2 p2, t=3 p3.
inline float lagrange3 (float t, float p0, float p1, float p2, float p3)
{
    const float a = t - 3.0f, b = t - 2.0f, c = 1.0f - t, d = t - 1.0f;
    return t * (p2 * a * c * 0.5f + p1 * b * a * 0.5f + (d * b / 6.0f) * p3)
         + (a * b * c / 6.0f) * p0;
}
} // namespace schmerz::effects::wobble
