// Sanity checks on the distortion curves. Build: clang++ -std=c++17 -I../Source CurvesTest.cpp && ./a.out
#include "distortion/Curves.h"
#include <cassert>
#include <cstdio>

using namespace schmerz::distortion;

int main()
{
    for (float a : { 0.0f, 0.25f, 0.5f, 1.0f })
        for (float x = -1.0f; x <= 1.0f; x += 0.05f)
        {
            assert (std::fabs (softClip (x, a)) <= 1.0f);                       // ceiling
            assert (std::fabs (diode (x, a) + diode (-x, a)) < 1e-5f);          // odd symmetry
            assert (std::fabs (tube (x, a) + tube (-x, a)) < 1e-5f);
            assert (diode (x, a) * x >= 0.0f && tube (x, a) * x >= 0.0f);       // sign preserved
        }

    // amount = 0 is a clean pass-through for these curves
    for (float x = -1.0f; x <= 1.0f; x += 0.1f)
    {
        assert (std::fabs (diode (x, 0.0f) - x) < 1e-6f);
        assert (std::fabs (tube (x, 0.0f) - x) < 1e-6f);
        assert (std::fabs (softClip (x, 0.0f) - x) < 1e-6f);
    }

    // saturator differs between halves only below the knee (0.2 at full amount), identical above it
    assert (std::fabs (saturator (0.1f, 1.0f) + saturator (-0.1f, 1.0f)) > 1e-3f);
    assert (std::fabs (saturator (0.5f, 1.0f) + saturator (-0.5f, 1.0f)) < 1e-5f);
    const float knee = 3.0f / (2.0f * 5.0f + 5.0f);
    assert (std::fabs (saturator (knee - 1e-4f, 1.0f) - saturator (knee + 1e-4f, 1.0f)) < 1e-2f);

    std::puts ("curves ok");
}
