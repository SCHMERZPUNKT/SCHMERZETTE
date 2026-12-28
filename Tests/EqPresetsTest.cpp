// Build: clang++ -std=c++17 -Wall -Wextra -Werror -I../Source EqPresetsTest.cpp && ./a.out
#include "eq/Presets.h"
#include "eq/PresetTables.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace schmerz::eq;
namespace tb = schmerz::eq::tables;

static std::vector<Band> bandsFrom (const tb::BandRow* rows, int n)
{
    std::vector<Band> out ((size_t) n);
    for (int i = 0; i < n; ++i) { out[(size_t) i].frequencyHz = rows[i].frequencyHz; out[(size_t) i].type = rows[i].type; }
    return out;
}

int main()
{
    // Enable rule: values[0] is the sample rate. Threshold is sr * 0.5f - 1 (strict less-than, single precision).
    {
        std::vector<Band> b = bandsFrom (tb::eqPresetIV, 6);
        changeBandValues (b, { 44100.0f });                 // threshold 22049
        for (auto& x : b) assert (x.enabled);                // every row is below 22 kHz (16080 Hz is the highest)
    }
    {
        std::vector<Band> b = bandsFrom (tb::eqPresetIV, 6);
        changeBandValues (b, { 32000.0f });                 // threshold 15999: the 16080 Hz peak is disabled
        assert (b[4].frequencyHz == 1.608e4f && !b[4].enabled);
        assert (b[5].enabled && b[0].enabled);
    }
    {
        std::vector<Band> b (1); b[0].frequencyHz = 22049.0f;
        changeBandValues (b, { 44100.0f });                 // strict: a band exactly at the threshold is off
        assert (!b[0].enabled);
    }

    // Quality preset: values = {v0, sample rate}. Band 0 goes 350 -> 20 Hz, the last band 3000 -> min(20000, sr/2 - 2).
    {
        QualityPresetConstants c;
        Band first, last;
        qualityPresetChangeBandValues (first, last, c, { 0.0f, 44100.0f });
        assert (std::fabs (first.frequencyHz - 350.0f) < 1e-3f && std::fabs (last.frequencyHz - 3000.0f) < 1e-3f);
        qualityPresetChangeBandValues (first, last, c, { 1.0f, 44100.0f });
        assert (std::fabs (first.frequencyHz - 20.0f) < 1e-3f && std::fabs (last.frequencyHz - 20000.0f) < 1e-3f);
        qualityPresetChangeBandValues (first, last, c, { 0.5f, 8000.0f });   // Nyquist-2 = 3998 Hz caps the high band
        assert (std::fabs (last.frequencyHz - (3000.0f + (3998.0f - 3000.0f) * 0.5f)) < 1e-2f);
        for (float v = 0.0f; v <= 1.0f; v += 0.1f)
        {
            qualityPresetChangeBandValues (first, last, c, { v, 44100.0f });
            assert (first.frequencyHz > 0.0f && last.frequencyHz > 0.0f);   // never negative for v0 in [0, 1]
        }
    }

    // Distortion tone preset: gain = 10^(dB/20) with dB = lo + (hi - lo) * v0; exactly 0 at or below -100 dB.
    {
        Band b0;
        distortionPresetChangeBandValues (b0, -40.0f, 0.0f, { 0.0f });
        assert (std::fabs (b0.linearGain - 0.01f) < 1e-6f);
        distortionPresetChangeBandValues (b0, -120.0f, -100.0f, { 0.0f });
        assert (b0.linearGain == 0.0f);
        distortionPresetChangeBandValues (b0, -20.0f, 0.0f, { 0.5f });   // dB = -10
        assert (std::fabs (b0.linearGain - std::pow (10.0f, -0.5f)) < 1e-5f);
    }

    // Table data: the filter types of each preset table.
    {
        const int eq1[] = { 0, 2, 2, 2, 4 }, eq2[] = { 0, 1, 2, 2, 3, 4 }, eq4[] = { 0, 1, 2, 2, 2, 4 };
        const int n4[]  = { 2, 2, 5, 2, 3, 4 }, n1[] = { 0, 1, 2, 2, 3, 4 };
        for (int i = 0; i < 5; ++i) assert (tb::eqPresetI[i].type == eq1[i]);
        for (int i = 0; i < 6; ++i) { assert (tb::eqPresetII[i].type == eq2[i]); assert (tb::eqPresetIV[i].type == eq4[i]); }
        for (int i = 0; i < 6; ++i) { assert (tb::noisePresetI[i].type == n1[i]); assert (tb::noisePresetIV[i].type == n4[i]); }
        // 10^expArg is the band's extra parameter (as an int here). Gain stays 1.0.
        assert ((int) std::pow (10.0f, tb::eqPresetI[1].expArg) == 2);
        assert (tb::eqPresetI[1].type == 2 && tb::eqPresetI[1].hasExpArg);
    }

    std::puts ("eq presets ok");
}
