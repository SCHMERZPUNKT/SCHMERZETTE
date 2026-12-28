// effects::EQ: the cassette EQ. Base: engine::effects::eq::Equalizer. Gated by the Enable Cassette toggle.
// Parameter "EQ1-4" selects one of four preset tables (eqPresetI..IV in eq/PresetTables.h); index 0 is the default.
#pragma once
#include "engine/effects/eq/Equalizer.h"
#include "engine/services/ParametersTreeStateService.h"
#include "effects/EqPresets.h"
#include <algorithm>
#include <memory>
#include <vector>

namespace schmerz::effects
{
class EQ final : public engine::effects::eq::Equalizer
{
public:
    // Builds the four preset tables, starts from the first one, and registers the "EQ1-4" choice.
    void dspCreate() override
    {
        presetList.clear();
        presetList.push_back (std::make_shared<presets::TablePreset> (schmerz::eq::tables::eqPresetI));
        presetList.push_back (std::make_shared<presets::TablePreset> (schmerz::eq::tables::eqPresetII));
        presetList.push_back (std::make_shared<presets::TablePreset> (schmerz::eq::tables::eqPresetIII));
        presetList.push_back (std::make_shared<presets::TablePreset> (schmerz::eq::tables::eqPresetIV));
        settings = presetList[0];

        juce::StringArray items { "I", "II", "III", "IV" };
        choice = new juce::AudioParameterChoice (juce::ParameterID (choiceName), choiceName, items, 0);
        treeState->addProcessorParameter (choice, nullptr);
    }

    // When the preset index or the sample rate changes (and the rate is positive), the bands
    // are replaced with the selected preset's bands.
    void prepare() override
    {
        const int index = std::clamp (choice->getIndex(), 0, (int) presetList.size() - 1);
        if ((index != appliedIndex || spec.sampleRate != appliedSampleRate) && spec.sampleRate > 0.0)
        {
            updateBands (presetList[(size_t) index]->bands);
            appliedIndex = index;
            appliedSampleRate = spec.sampleRate;
        }
    }

    // Passes the sample rate to every preset (a no-op for the tables), then sets up the filters.
    void dspAfterUpdateProcessSpec() override
    {
        for (auto& preset : presetList)
            preset->changeBandValues ({ (float) spec.sampleRate });
        engine::effects::eq::Equalizer::dspAfterUpdateProcessSpec();
    }

private:
    static constexpr const char* choiceName = "EQ1-4";
    juce::AudioParameterChoice* choice = nullptr;
    std::vector<std::shared_ptr<engine::effects::eq::EqualizerSettings>> presetList;
    int    appliedIndex = 0;
    double appliedSampleRate = 0.0;
};
} // namespace schmerz::effects
