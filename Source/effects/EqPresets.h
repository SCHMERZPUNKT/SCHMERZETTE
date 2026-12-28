// EQ preset settings for the element classes (JUCE). The same numbers and rules as the JUCE-free eq/Presets.h.
// Each class is an engine::effects::eq::EqualizerSettings; the owning effect copies its bands into its filters.
#pragma once
#include "engine/effects/eq/Equalizer.h"
#include "eq/PresetTables.h"
#include <cmath>
#include <memory>
#include <vector>

namespace schmerz::effects::presets
{
// One band with the given type, frequency, Q, gain, flags and enabled state.
inline std::shared_ptr<engine::effects::eq::Band> makeBand (int type, float freq, float q, float gain, unsigned flags, bool enabled)
{
    auto b = std::make_shared<engine::effects::eq::Band>();
    b->type = type;
    b->frequency = freq;
    b->q = q;
    b->gain = gain;
    b->flags = flags;
    b->enabled = enabled;
    return b;
}

// EQ presets I..IV, built from the rows in eq/PresetTables.h. Gain is 1.0 for every row.
// changeBandValues: values[0] is the sample rate. A band is enabled when its frequency is below sr * 0.5 - 1.
class TablePreset final : public engine::effects::eq::EqualizerSettings
{
public:
    template <std::size_t N>
    explicit TablePreset (const schmerz::eq::tables::BandRow (&rows)[N])
    {
        for (const auto& r : rows)
        {
            const unsigned flags = r.hasExpArg ? (unsigned) (int) std::pow (10.0f, r.expArg) : 0u;
            bands.push_back (makeBand (r.type, r.frequencyHz, r.q, 1.0f, flags, r.enabled));
        }
    }

    void changeBandValues (const std::vector<float>& values) override
    {
        if (bands.empty() || values.empty()) return;
        const float threshold = values[0] * 0.5f - 1.0f;
        for (auto& b : bands)
            b->enabled = b->frequency < threshold;
    }
};

// Quality preset: two bands. Band 0 is type 0 (starts at 350 Hz, ends at 20 Hz), band 1 is type 4 (starts at 20 kHz,
// ends at 3 kHz). Q = 1, enabled.
class QualityPreset final : public engine::effects::eq::EqualizerSettings
{
public:
    QualityPreset()
    {
        bands.push_back (makeBand (0, 20.0f, 1.0f, 1.0f, 1u, true));
        bands.push_back (makeBand (4, 20000.0f, 1.0f, 0.0f, 1u, true));
    }

    // values = { quality parameter, sample rate }. first = 350 + (20 - 350) * q; last = 3000 + (min(20000, sr/2 - 2) - 3000) * q.
    void changeBandValues (const std::vector<float>& values) override
    {
        if (bands.size() < 2 || values.size() < 2) return;
        const float q = values[0];
        float high = values.back() * 0.5f - 2.0f;
        if (20000.0f < high) high = 20000.0f;
        bands[0]->frequency = 350.0f + (20.0f - 350.0f) * q;
        bands[1]->frequency = 3000.0f + (high - 3000.0f) * q;
    }
};

// Distortion tone preset: one high shelf (type 3) at 4 kHz, Q 1.1, gain 1.0 until changeBandValues sets it.
// dB = -8 + 16 * tone, gain = 10^(dB/20), and 0 when dB <= -100.
class DistortionPreset final : public engine::effects::eq::EqualizerSettings
{
public:
    DistortionPreset()
    {
        bands.push_back (makeBand (3, 4000.0f, 1.1f, 1.0f, 0u, true));
    }

    void changeBandValues (const std::vector<float>& values) override
    {
        if (bands.empty() || values.empty()) return;
        const float dB = dbLow + (dbHigh - dbLow) * values[0];
        bands[0]->gain = (-100.0f < dB) ? std::pow (10.0f, dB * 0.05f) : 0.0f;
    }

    float dbLow = -8.0f;
    float dbHigh = 8.0f;
};
} // namespace schmerz::effects::presets
