// Build: clang++ -std=c++17 -Wall -Wextra -Werror -I../Source PresetWiringTest.cpp && ./a.out
// Checks the tone and quality mappings used by the EQ presets (eq/Presets.h, JUCE-free).
#include "eq/Presets.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace schmerz::eq;

int main()
{
    // Distortion tone preset: dB = -8 + 16 * tone, gain = 10^(dB/20). 0.5 is 0 dB.
    {
        Band b;
        b.type = 3;
        b.frequencyHz = 4000.0f;
        b.q = 1.1f;
        distortionPresetChangeBandValues (b, -8.0f, 8.0f, { 0.5f });
        assert (std::fabs (b.linearGain - 1.0f) < 1e-6f);
        distortionPresetChangeBandValues (b, -8.0f, 8.0f, { 0.0f });
        assert (std::fabs (b.linearGain - std::pow (10.0f, -0.4f)) < 1e-6f);
        distortionPresetChangeBandValues (b, -8.0f, 8.0f, { 1.0f });
        assert (std::fabs (b.linearGain - std::pow (10.0f, 0.4f)) < 1e-5f);
    }

    // QualityPreset: quality 0 gives 350 Hz / 3 kHz; quality 1 gives 20 Hz / min(20 kHz, sr/2 - 2).
    {
        Band lo, hi;
        QualityPresetConstants c;
        qualityPresetChangeBandValues (lo, hi, c, { 0.0f, 44100.0f });
        assert (lo.frequencyHz == 350.0f && hi.frequencyHz == 3000.0f);
        qualityPresetChangeBandValues (lo, hi, c, { 1.0f, 44100.0f });
        assert (lo.frequencyHz == 20.0f && hi.frequencyHz == 20000.0f);
        qualityPresetChangeBandValues (lo, hi, c, { 1.0f, 32000.0f });
        assert (std::fabs (hi.frequencyHz - 15998.0f) < 1e-2f);
    }

    std::printf ("ok\n");
    return 0;
}
