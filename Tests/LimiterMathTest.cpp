// Build: clang++ -std=c++17 -Wall -Wextra -Werror -I../Source LimiterMathTest.cpp && ./a.out
// Checks the Limiter's pure math (effects/LimiterMath.h, JUCE-free).
#include "effects/LimiterMath.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace schmerz::effects::limiter;

int main()
{
    // Coefficient: exp(-2*pi*1000 / (sr * ms)). 10 ms at 44.1 kHz is about 0.98586; times below 0.001 ms give 0.
    assert (std::fabs (coefficient (44100.0, 10.0f) - 0.985858f) < 1e-4f);
    assert (coefficient (44100.0, 0.0f) == 0.0f);

    // Envelope: rising input uses the attack coefficient, falling input the release coefficient.
    assert (std::fabs (envelopeStep (1.0f, 0.0f, 0.0f, 0.5f) - 1.0f) < 1e-6f);   // attack 0: jumps to the input
    assert (std::fabs (envelopeStep (0.0f, 1.0f, 0.0f, 0.5f) - 0.5f) < 1e-6f);   // release 0.5: halfway down

    // Static gain: unity below the threshold (0.398 = -8 dB), and (level/threshold)^(1/4 - 1) above it.
    const float thr = 0.39810717f, invThr = 1.0f / thr, invRatio = 0.25f;
    assert (staticGain (0.1f, thr, invThr, invRatio) == 1.0f);
    assert (std::fabs (staticGain (2.0f * thr, thr, invThr, invRatio) - std::pow (2.0f, -0.75f)) < 1e-5f);
    assert (std::fabs (staticGain (thr, thr, invThr, invRatio) - 1.0f) < 1e-6f);   // at threshold, no reduction

    std::printf ("LimiterMathTest: all checks passed\n");
    return 0;
}
