// engine::effects::eq: parametric EQ built from juce::dsp IIR filters, one per band.
#pragma once

#include "../Dsp.h"
#include <juce_dsp/juce_dsp.h>
#include <memory>
#include <vector>

namespace engine::effects::eq
{

// One band as stored in EqualizerSettings::bands:
//   type:      0..7, selects the filter design (see updateBands)
//   frequency: Hz
//   q:         quality factor (types 0, 1, 2, 3, 4 use it)
//   gain:      linear gain (types 1, 2, 3 use it)
//   flags:     filter order for types 6 and 7 (signed; see updateBands)
//   enabled:   a disabled band is skipped
struct Band
{
    int          type      = 0;
    float        frequency = 0.0f;
    float        q         = 1.0f;
    float        gain      = 0.0f;
    unsigned int flags     = 0;
    bool         enabled   = false;
};

// Holds the band list. Presets subclass it and override changeBandValues. The base version does nothing.
class EqualizerSettings
{
public:
    virtual ~EqualizerSettings() = default;
    virtual void changeBandValues (const std::vector<float>& values) { (void) values; }

    std::vector<std::shared_ptr<Band>> bands;
};

class Equalizer : public Dsp
{
public:
    using Filter = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                                  juce::dsp::IIR::Coefficients<float>>;

    // Builds the filters from the settings' bands, if settings are set.
    void dspCreate() override;

    // Runs every filter in turn over the AudioBuffer it is given.
    void dspProcess (juce::AudioBuffer<float>& buffer, const ProcessorInfo& info) override;

    // If there are no filters yet, builds them with updateBands; then prepares each filter with the ProcessSpec.
    void dspAfterUpdateProcessSpec() override;

    // Converts each enabled band into biquad coefficients (see Equalizer.cpp) and updates the filter array.
    virtual void updateBands (const std::vector<std::shared_ptr<Band>>& bands);

    std::shared_ptr<EqualizerSettings> settings;

    juce::OwnedArray<Filter> filters;

private:
    // Wraps one coefficient set in a filter and appends it to `filters` (used by updateBands).
    void addFilter (juce::dsp::IIR::Coefficients<float>::Ptr coefficients);
};

} // namespace engine::effects::eq
