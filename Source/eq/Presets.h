// Preset band logic for the EQ presets. JUCE-free.
// Band data is in PresetTables.h.
#pragma once
#include <cmath>
#include <vector>

namespace schmerz::eq
{
struct Band
{
    int   type = 0;             // IIR design selector (see PresetTables.h)
    float frequencyHz = 0.0f;
    float q = 1.0f;
    float linearGain = 1.0f;    // 1.0 in every preset; read by types 1, 2, 3 only
    int   order = 1;            // Butterworth order, read by types 6 and 7 only
    bool  enabled = true;
};

// Shared changeBandValues for the EQ and noise presets. values[0] is the sample rate in Hz.
// A band is enabled when its frequency is below sampleRate * 0.5 - 1 Hz.
inline void changeBandValues (std::vector<Band>& bands, const std::vector<float>& values)
{
    if (bands.empty() || values.empty()) return;
    const float threshold = values[0] * 0.5f - 1.0f;
    for (auto& band : bands)
        band.enabled = band.frequencyHz < threshold;
}

// Distortion tone preset. values[0] is the tone parameter. dB = lo + (hi - lo) * tone.
// Band 0 linear gain = 10^(dB/20) when dB > -100, otherwise 0.
inline void distortionPresetChangeBandValues (Band& band0, float dbLo, float dbHi, const std::vector<float>& values)
{
    const float dB = dbLo + (dbHi - dbLo) * values[0];
    band0.linearGain = (-100.0f < dB) ? std::pow (10.0f, dB * 0.05f) : 0.0f;
}

// Quality preset. values = {quality parameter v0, sample rate}. values.back() is the sample rate.
// Constants: maxFreq 20000, midFreq 3000, lowStart 350, lowEnd 20.
//   first.freq = 350 + (20 - 350) * v0
//   last.freq  = 3000 + (min(20000, sr * 0.5 - 2) - 3000) * v0
struct QualityPresetConstants
{
    float maxFreq = 20000.0f, midFreq = 3000.0f, lowStart = 350.0f, lowEnd = 20.0f;
};

inline void qualityPresetChangeBandValues (Band& first, Band& last, const QualityPresetConstants& c, const std::vector<float>& values)
{
    const float v0 = values[0];
    float highTarget = values.back() * 0.5f - 2.0f;   // values.back() = sample rate
    if (c.maxFreq < highTarget) highTarget = c.maxFreq;
    first.frequencyHz = c.lowStart + (c.lowEnd - c.lowStart) * v0;
    last.frequencyHz  = c.midFreq + (highTarget - c.midFreq) * v0;
}
} // namespace schmerz::eq
