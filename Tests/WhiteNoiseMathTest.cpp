// Build: clang++ -std=c++17 -Wall -Wextra -Werror -I../Source WhiteNoiseMathTest.cpp && ./a.out
// Covers effects/WhiteNoiseMath.h (LCG draws, Gaussian source, envelope, silence gate) and effects/LabelMath.h.
#include "effects/LabelMath.h"
#include "effects/WhiteNoiseMath.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace schmerz::effects;

int main()
{
    // Uniform draws: same seed gives the same sequence, and every draw is in [0, 0.9999999].
    {
        dropouts::Lcg48 a, b;
        a.state = b.state = 12345;
        for (int i = 0; i < 1000; ++i)
        {
            const float u = noise::uniform (a), v = noise::uniform (b);
            assert (u == v);
            assert (u >= 0.0f && u <= 0.9999999f);
        }
    }

    // Gaussian source: out = level * (g - 0.5), g standard normal. With level 1: mean -0.5, variance 1.
    {
        dropouts::Lcg48 rng;
        rng.state = 987654321;
        const int n = 400000;
        std::vector<float> out ((size_t) n);
        noise::fillNoise (rng, 1.0f, out.data(), n);
        double mean = 0.0, var = 0.0;
        for (float x : out) mean += x;
        mean /= n;
        for (float x : out) var += (x - mean) * (x - mean);
        var /= n;
        assert (std::fabs (mean + 0.5) < 0.01);
        assert (std::fabs (var - 1.0) < 0.02);
    }

    // Level scales the output linearly, from the same RNG state.
    {
        dropouts::Lcg48 r1, r2;
        r1.state = r2.state = 42;
        float a[16], b[16];
        noise::fillNoise (r1, 0.5f, a, 16);
        noise::fillNoise (r2, 1.0f, b, 16);
        for (int i = 0; i < 16; ++i)
            assert (std::fabs (a[i] - 0.5f * b[i]) < 1e-6f);
    }

    // Silence gate: peak 0 and anything at or below -100 dB count as silence.
    assert (! noise::hasSignal (0.0f));
    assert (! noise::hasSignal (1e-6f));    // -120 dB
    assert (! noise::hasSignal (1e-5f));    // exactly -100 dB
    assert (noise::hasSignal (1e-4f));      // -80 dB

    // Envelope, 44.1 kHz, 512-sample blocks: riseSteps = int(44100 * 0.05 / 512) = 4, fallSteps = int(44100 / 512) = 86.
    {
        noise::Envelope e;
        const double sr = 44100.0;
        const int n = 512;
        const float t = 0.036f;   // 2 * 0.018, the target at the top of the Volume range
        const float l1 = e.update (true, t, sr, n);
        assert (e.riseSteps == 4 && e.armed);
        assert (std::fabs (l1 - t / 4.0f) < 1e-7f);
        assert (std::fabs (e.update (true, t, sr, n) - 2.0f * t / 4.0f) < 1e-7f);
        assert (std::fabs (e.update (true, t, sr, n) - 3.0f * t / 4.0f) < 1e-7f);
        assert (std::fabs (e.update (true, t, sr, n) - t) < 1e-6f);
        assert (e.update (true, t, sr, n) == t);          // armed and at target: snaps to target

        const float d1 = e.update (false, t, sr, n);      // first silent block computes fallSteps
        assert (e.fallSteps == 86 && ! e.armed);
        assert (std::fabs (d1 - (t - t / 86.0f)) < 1e-6f);
        for (int i = 0; i < 200; ++i)
            e.update (false, t, sr, n);
        assert (e.level <= 1e-6f);                         // decayed to zero: no noise
    }

    // Labels. Gain: min is "-inf", otherwise one decimal, no unit. WhiteNoise volume: value / 0.018, two decimals.
    assert (labels::gainDb (-40.0f, -40.0f) == "-inf");
    assert (labels::gainDb (0.0f, -40.0f) == "0.0");
    assert (labels::gainDb (-3.7f, -40.0f) == "-3.7");
    assert (labels::noiseVolume (0.0f) == "0.00");
    assert (labels::noiseVolume (0.009f) == "0.50");
    assert (labels::noiseVolume (0.018f) == "1.00");

    std::printf ("ok\n");
    return 0;
}
