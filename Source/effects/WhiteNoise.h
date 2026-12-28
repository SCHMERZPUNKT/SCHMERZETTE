// effects::WhiteNoise: Gaussian noise under the signal, shaped by one of four EQ presets (Noise Type).
// Base: engine::effects::eq::Equalizer. Pure math: effects/WhiteNoiseMath.h.
// dspCreate registers two host parameters: "Volume" and "Noise Type".
#pragma once
#include "engine/effects/eq/Equalizer.h"
#include "effects/EqPresets.h"
#include "effects/LabelMath.h"
#include "effects/WhiteNoiseMath.h"
#include "Parameters.h"
#include "engine/services/ParametersTreeStateService.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <juce_core/juce_core.h>
#include <vector>

namespace schmerz::effects
{
class WhiteNoise final : public engine::effects::eq::Equalizer
{
public:
    // Volume: 0..0.018, default 0, label = labels::noiseVolume. Noise Type: items "Noise I".."Noise IV", default index 0.
    // Builds the four noise presets and makes preset 0 the settings. Seeds the RNG randomly.
    void dspCreate() override
    {
        presetList.clear();
        presetList.push_back (std::make_shared<presets::TablePreset> (schmerz::eq::tables::noisePresetI));
        presetList.push_back (std::make_shared<presets::TablePreset> (schmerz::eq::tables::noisePresetII));
        presetList.push_back (std::make_shared<presets::TablePreset> (schmerz::eq::tables::noisePresetIII));
        presetList.push_back (std::make_shared<presets::TablePreset> (schmerz::eq::tables::noisePresetIV));
        settings = presetList[0];

        const auto& v = schmerz::specs::noiseVolume;
        volumeParam = new juce::AudioParameterFloat (
            juce::ParameterID (v.id), v.id,
            juce::NormalisableRange<float> (v.min, v.max, 0.0f, v.skew, false),
            v.defaultValue,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (
                [] (float value, int) { return juce::String (schmerz::effects::labels::noiseVolume (value)); }));
        treeState->addProcessorParameter (volumeParam, nullptr);

        juce::StringArray items;
        for (const char* item : schmerz::specs::noiseTypeItems)
            items.add (item);
        typeParam = new juce::AudioParameterChoice (juce::ParameterID (schmerz::specs::noiseTypeName),
                                                    schmerz::specs::noiseTypeName, items, 0);
        treeState->addProcessorParameter (typeParam, nullptr);

        rng.state = (std::uint64_t) juce::Random().nextInt64() & ((1ULL << 48) - 1);
    }

    // Noise type is the nearest integer of the choice index. When the type or the sample rate changes,
    // the settings become that preset and its bands are rebuilt. The volume is doubled for noise type IV.
    void prepare() override
    {
        const int index = juce::jlimit (0, 3, (int) std::nearbyint (typeParam->getIndex()));
        if ((index != appliedType || spec.sampleRate != appliedSampleRate) && spec.sampleRate > 0.0)
        {
            appliedType = index;
            settings = presetList[(size_t) index];
            updateBands (settings->bands);
            appliedSampleRate = spec.sampleRate;
        }
        const float raw = volumeParam->get();
        volume = (appliedType == 3) ? raw + raw : raw;
    }

    // Passes the sample rate to every preset, then sets up the filters.
    void dspAfterUpdateProcessSpec() override
    {
        for (auto& p : presetList)
            p->changeBandValues ({ (float) spec.sampleRate });
        engine::effects::eq::Equalizer::dspAfterUpdateProcessSpec();
    }

    // 1. Silence check: no signal when the buffer has no channels, the replace flag is set, or the peak is at or under -100 dB.
    // 2. Envelope: ramps toward 2 * volume while there is signal, decays while there is not.
    // 3. When the level is above zero: Gaussian noise per channel, EQ'd by the selected preset.
    // 4. The noise is added to the buffer. The first channel gets a copy instead when the replace flag is set; the flag is then cleared.
    void dspProcess (juce::AudioBuffer<float>& buffer, const engine::ProcessorInfo& info) override
    {
        const int numChannels = (int) info.numChannels;
        const int numSamples  = info.numSamples;

        bool signal = false;
        if (! replaceFirstChannel && buffer.getNumChannels() > 0)
        {
            float peak = 0.0f;
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            {
                const auto* in = buffer.getReadPointer (ch);
                for (int n = 0; n < buffer.getNumSamples(); ++n)
                    peak = std::max (peak, std::abs (in[n]));
            }
            signal = noise::hasSignal (peak);
        }

        const float level = envelope.update (signal, volume + volume, spec.sampleRate, numSamples);
        if (! (level > 0.0f))
            return;

        bool generated = false;
        if (numChannels > 0 && numSamples > 0)
        {
            noiseBuffer.setSize (numChannels, numSamples, false, false, true);
            for (int ch = 0; ch < numChannels; ++ch)
                noise::fillNoise (rng, level, noiseBuffer.getWritePointer (ch), numSamples);
            generated = true;
        }

        engine::effects::eq::Equalizer::dspProcess (noiseBuffer, info);

        if (generated)
        {
            for (int ch = 0; ch < numChannels && ch < buffer.getNumChannels(); ++ch)
            {
                auto* out = buffer.getWritePointer (ch);
                const auto* src = noiseBuffer.getReadPointer (ch);
                if (replaceFirstChannel)
                {
                    std::copy (src, src + numSamples, out);
                    replaceFirstChannel = false;   // cleared after the first copy
                }
                else
                {
                    for (int n = 0; n < numSamples; ++n)
                        out[n] += src[n];
                }
            }
        }
    }

    // When true, the first channel is replaced by the noise instead of having it added. False by default.
    bool replaceFirstChannel = false;

private:
    juce::AudioParameterFloat*  volumeParam = nullptr;
    juce::AudioParameterChoice* typeParam   = nullptr;
    std::vector<std::shared_ptr<engine::effects::eq::EqualizerSettings>> presetList;

    int    appliedType = 0;
    double appliedSampleRate = 0.0;
    float  volume = 0.0f;
    noise::Envelope envelope;
    dropouts::Lcg48 rng;
    juce::AudioBuffer<float> noiseBuffer;
};
} // namespace schmerz::effects
