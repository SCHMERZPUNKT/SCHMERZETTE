// Build: clang++ -std=c++17 -I../Source WobbleMathTest.cpp && ./a.out
#include "effects/WobbleMath.h"
#include <cassert>
#include <cmath>
#include <initializer_list>
#include <cstdio>

using namespace schmerz::effects::wobble;

int main()
{
    // Lagrange3 passes through its four nodes exactly.
    const float p[4] = { 0.25f, -0.5f, 0.75f, 0.1f };
    assert (std::fabs (lagrange3 (0.0f, p[0], p[1], p[2], p[3]) - p[0]) < 1e-6f);
    assert (std::fabs (lagrange3 (1.0f, p[0], p[1], p[2], p[3]) - p[1]) < 1e-6f);
    assert (std::fabs (lagrange3 (2.0f, p[0], p[1], p[2], p[3]) - p[2]) < 1e-6f);
    assert (std::fabs (lagrange3 (3.0f, p[0], p[1], p[2], p[3]) - p[3]) < 1e-6f);

    // Zero depth: delay is the 350-sample centre, whatever the phases.
    assert (std::fabs (delaySamples (0.0f, 0.0f, 1.0f, 2.0f) - centerSamples) < 1e-4f);

    // Wow alone never pulls the delay below the centre (one-sided term).
    for (float ph = 0.0f; ph < twoPi; ph += 0.1f)
        assert (delaySamples (0.001f, 0.0f, ph, 0.0f) >= centerSamples - 1e-4f);

    // Phase wrap stays in range.
    assert (wrapPhase (13.0f) >= 0.0f && wrapPhase (13.0f) < twoPi);
    // Bad input must neither hang nor escape the range: infinity, NaN and values too large to step down by 2 pi.
    for (float bad : { INFINITY, -INFINITY, NAN, 1.0e9f, 3.0e38f })
        assert (wrapPhase (bad) >= 0.0f && wrapPhase (bad) < twoPi);

    std::puts ("wobble math ok");
}
