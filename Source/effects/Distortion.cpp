// effects::Distortion implementation. See Distortion.h.
#include "effects/Distortion.h"
#include "Parameters.h"
#include "engine/services/ParametersTreeStateService.h"
#include "effects/EqPresets.h"
#include <cmath>

namespace schmerz::effects
{
void Distortion::dspProcess (juce::AudioBuffer<float>& buffer, const engine::ProcessorInfo& info)
{
    const float amount = drive.getNextValue();
    auto* chans = buffer.getArrayOfWritePointers();
    shapers[(size_t) shaperIndex]->distort (chans, (int) info.numChannels, buffer.getNumSamples(), amount, spec.sampleRate);
    engine::effects::eq::Equalizer::dspProcess (buffer, info);
}

void Distortion::prepare()
{
    // Drive and tone: SmoothedValue::setTargetValue, which only restarts the ramp when the value changed.
    drive.setTargetValue (driveParam->get());
    tone.setTargetValue (toneParam->get());

    // Choice index is the nearest integer.
    shaperIndex = (int) std::nearbyint (typeParam->getIndex());

    // Tone EQ is rebuilt only when the tone value or the sample rate changed.
    const float toneNow = tone.getCurrentValue();   // TODO: confirm the tone value source
    if (toneNow != appliedTone || spec.sampleRate != appliedSampleRate)
    {
        // When the sample rate is set, push the new tone into the settings and rebuild the band filters.
        if (spec.sampleRate > 0.0)
        {
            settings->changeBandValues ({ toneNow });   // TODO: settings is not null-checked
            updateBands (settings->bands);
            appliedSampleRate = spec.sampleRate;
        }
        appliedTone = toneNow;
    }
}

void Distortion::dspAfterUpdateProcessSpec()
{
    // Both smoothers take the same step count and start at their target.
    drive.reset (smoothingSteps);
    drive.setCurrentAndTargetValue (drive.getTargetValue());
    tone.reset (smoothingSteps);
    tone.setCurrentAndTargetValue (tone.getTargetValue());
    // Updates the bands if there are no tone filters yet, then prepares every filter.
    engine::effects::eq::Equalizer::dspAfterUpdateProcessSpec();
}

// Creates the "Drive" and "Tone" floats and the "Type" choice.
// If the creator did not set settings, the tone preset is used: one high shelf at 4 kHz, -8..+8 dB.
void Distortion::dspCreate()
{
    if (! settings)
        settings = std::make_shared<presets::DistortionPreset>();

    auto addFloat = [this] (const schmerz::specs::FloatSpec& s)
    {
        auto* p = new juce::AudioParameterFloat (juce::ParameterID (s.id), s.id, s.min, s.max, s.defaultValue);
        treeState->addProcessorParameter (p, nullptr);
        return p;
    };
    driveParam = addFloat (schmerz::specs::distDrive);
    toneParam  = addFloat (schmerz::specs::distTone);

    juce::StringArray items;
    for (const char* item : schmerz::specs::distTypeItems)
        items.add (item);
    typeParam = new juce::AudioParameterChoice (juce::ParameterID (schmerz::specs::distTypeName), schmerz::specs::distTypeName, items, 0);
    treeState->addProcessorParameter (typeParam, nullptr);

    shapers = distortion::makeShapers();
}
} // namespace schmerz::effects
