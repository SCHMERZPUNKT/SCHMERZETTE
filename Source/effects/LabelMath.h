// Value-to-text rules for two parameter labels. JUCE-free.
#pragma once
#include <cstdio>
#include <string>

namespace schmerz::effects::labels
{
// Gain label: a value equal to the range minimum shows "-inf"; otherwise one decimal, no unit suffix.
inline std::string gainDb (float value, float rangeMin)
{
    if (value == rangeMin) return "-inf";
    char buf[32];
    std::snprintf (buf, sizeof buf, "%.1f", (double) value);
    return buf;
}

// Noise volume label: shows value / 0.018 with 2 decimals (0.018 is the range end).
inline constexpr float noiseVolumeScale = 0.018f;   // the Volume range maximum
inline std::string noiseVolume (float value)
{
    char buf[32];
    std::snprintf (buf, sizeof buf, "%.2f", (double) (value / noiseVolumeScale));
    return buf;
}
} // namespace schmerz::effects::labels
