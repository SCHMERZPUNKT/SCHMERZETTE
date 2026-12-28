// Build: clang++ -std=c++17 -I../Source DownsampleTest.cpp && ./a.out
#include "distortion/Downsample.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using schmerz::distortion::Downsample;

int main()
{
    // amount 0: period 0, every sample triggers, so the buffer is unchanged (up to 32-bit quantisation).
    {
        Downsample d;
        float a[8] = { 0.1f, -0.2f, 0.3f, -0.4f, 0.5f, -0.6f, 0.7f, -0.8f };
        float* chans[1] = { a };
        const float before[8] = { 0.1f, -0.2f, 0.3f, -0.4f, 0.5f, -0.6f, 0.7f, -0.8f };
        d.process (chans, 1, 8, 0.0f, 44100.0);
        for (int i = 0; i < 8; ++i) assert (std::fabs (a[i] - before[i]) < 1e-6f);
    }

    // Large amount: triggers are sparse, so most samples repeat the last held value.
    {
        Downsample d;
        float a[20];
        for (int i = 0; i < 20; ++i) a[i] = (float) i / 20.0f;
        float* chans[1] = { a };
        d.process (chans, 1, 20, 1.0f, 44100.0);     // period = 45 * 44100 / 176400 = 11.25 samples
        // Counter reaches 12 at index 11 (period 11.25), so indices 0..10 hold the initial 0,
        // index 11 passes through, and index 12 holds it.
        for (int i = 0; i < 11; ++i) assert (a[i] == 0.0f);
        assert (std::fabs (a[11] - 11.0f / 20.0f) < 1e-6f);
        assert (std::fabs (a[12] - 11.0f / 20.0f) < 1e-6f);  // next sample holds the trigger's value
        assert (std::fabs (a[12] - a[11]) < 1e-6f);
    }

    // Quantise: truncates toward zero and saturates at the int32 range.
    assert (Downsample::quantise (0.5f, 2147483648.0f) == 0.5f);
    assert (Downsample::quantise (1.5f, 2147483648.0f) < 1.0f + 1e-6f);  // saturates at 2^31 - 1
    assert (Downsample::quantise (-1.0f, 2147483648.0f) == -1.0f);

    std::puts ("downsample ok");
}
