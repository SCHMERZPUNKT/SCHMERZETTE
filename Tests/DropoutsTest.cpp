// Build: clang++ -std=c++17 -Wall -Wextra -Werror -I../Source DropoutsTest.cpp && ./a.out
#include "effects/DropoutsMath.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace schmerz::effects::dropouts;

int main()
{
    // With zero threshold no dip ever starts, and with zero smoothing the gain stays at 1.
    {
        State st; st.reset (2);
        Settings s; s.amount = 1.0f; s.depth = -20.0f; s.threshold = 0.0f; s.smoothing = 0.5f;
        float a[64], b[64];
        for (int i = 0; i < 64; ++i) a[i] = b[i] = 0.5f;
        float* chans[2] = { a, b };
        for (int blk = 0; blk < 50; ++blk) process (st, s, chans, 2, 64, 44100.0);
        for (int i = 0; i < 64; ++i) assert (std::fabs (a[i] - 0.5f) < 1e-3f);
    }

    // Lcg48 output is in [0, 1).
    {
        Lcg48 r; r.state = 12345;
        for (int i = 0; i < 1000; ++i) { double v = r.next(); assert (v >= 0.0 && v < 1.0); }
    }

    // Dip depth is clamped to at most -5 dB, and is zero when amount is zero.
    {
        Settings s; s.amount = 1.0f; s.depth = -2.0f;
        assert (dipDepthDb (s) == -5.0f);
        s.amount = 0.0f;
        assert (dipDepthDb (s) == 0.0f);
    }

    // LFO increment uses the sample rate passed in.
    // amount 1 at 44100 Hz: 20 / 44100 * 2*pi per sample.
    {
        Settings s; s.amount = 1.0f;
        const float inc = lfoIncrement (s, 44100.0);
        assert (std::fabs (inc - (20.0f / 44100.0f) * twoPi) < 1e-9f);
        assert (std::fabs (lfoIncrement (s, 88200.0) - inc * 0.5f) < 1e-9f);
    }

    std::puts ("dropouts ok");
}
