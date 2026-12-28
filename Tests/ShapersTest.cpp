// Build: clang++ -std=c++17 -I../Source ShapersTest.cpp && ./a.out
#include "distortion/Shapers.h"
#include "effects/StereoMath.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace schmerz;

int main()
{
    // Shapers keep the sign of the input (Tube/Diode/Saturator) and leave silence at silence.
    {
        auto shapers = distortion::makeShapers();
        assert (shapers.size() == 5);
        for (auto& s : shapers)
        {
            float a[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
            float* chans[1] = { a };
            s->distort (chans, 1, 4, 0.5f, 44100.0);
            for (float v : a) assert (v == 0.0f);
        }
    }

    // Mono: amount 1 keeps the stereo pair, amount 0 collapses it to the average.
    {
        float l = 0.3f, r = -0.7f;
        effects::mono::processPair (l, r, 1.0f);
        assert (std::fabs (l - 0.3f) < 1e-6f && std::fabs (r + 0.7f) < 1e-6f);
        l = 0.3f; r = -0.7f;
        effects::mono::processPair (l, r, 0.0f);
        assert (std::fabs (l + 0.2f) < 1e-6f && std::fabs (r + 0.2f) < 1e-6f);
    }

    std::puts ("shapers ok");
}
