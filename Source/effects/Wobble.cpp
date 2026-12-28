// effects::Wobble implementation. See Wobble.h.
#include "effects/Wobble.h"
#include <algorithm>

namespace schmerz::effects
{
void Wobble::dspProcess (juce::AudioBuffer<float>& buffer, const engine::ProcessorInfo& info)
{
    const int numChannels = (int) info.numChannels;
    if (numChannels != cachedChannels)
        resetWowFlutterArrays (numChannels);

    // Phase increments are rate * 2pi / sampleRate, recomputed every block.
    const float wowInc     = wobble::phaseIncrement (wowRateHz, spec.sampleRate);
    const float flutterInc = wobble::phaseIncrement (flutterRateHz, spec.sampleRate);

    for (int ch = 0; ch < numChannels; ++ch)
    {
        const auto c = (size_t) ch;

        // Per-channel depth targets: only retarget when the value changed (SmoothedValue's own check).
        if (wowDepthSmooth[c].getTargetValue() != wowDepthTarget)
            wowDepthSmooth[c].setTargetValue (wowDepthTarget);
        if (flutterDepthSmooth[c].getTargetValue() != flutterDepthTarget)
            flutterDepthSmooth[c].setTargetValue (flutterDepthTarget);

        auto* data = buffer.getWritePointer (ch);
        for (int n = 0; n < info.numSamples; ++n)
        {
            wowPhase[c]     += wowInc;
            flutterPhase[c] += flutterInc;

            const float dW = wowDepthSmooth[c].getNextValue();
            const float dF = flutterDepthSmooth[c].getNextValue();

            float d = wobble::delaySamples (dW, dF, wowPhase[c], flutterPhase[c]);
            // Keep the read position inside the delay buffer.
            d = std::min (std::max (d, 0.0f), (float) maxDelaySamples);

            delay.setDelay (d);
            delay.pushSample (ch, data[n]);
            data[n] = delay.popSample (ch);
        }

        wowPhase[c]     = wobble::wrapPhase (wowPhase[c]);
        flutterPhase[c] = wobble::wrapPhase (flutterPhase[c]);
    }
}

// Reads the raw parameter values and maps the depths into their ranges.
void Wobble::prepare()
{
    wowRateHz      = wowRateParam->get();
    flutterRateHz  = flutterRateParam->get();
    wowDepthTarget = wowDepthLo + wowDepthParam->get() * (wowDepthHi - wowDepthLo);
    flutterDepthTarget = flutterDepthLo + flutterDepthParam->get() * (flutterDepthHi - flutterDepthLo);
}

void Wobble::dspAfterUpdateProcessSpec()
{
    // Sample rate, channel count and max block come from Dsp::spec.
    delay.setMaximumDelayInSamples (maxDelaySamples);
    delay.prepare ({ spec.sampleRate, spec.maximumBlockSize, spec.numChannels });
    delay.reset();
    const int steps = (int) (spec.sampleRate * (double) depthSmoothingSeconds);
    for (auto& s : wowDepthSmooth)     s.reset (steps), s.setCurrentAndTargetValue (wowDepthLo);
    for (auto& s : flutterDepthSmooth) s.reset (steps), s.setCurrentAndTargetValue (flutterDepthLo);
    // The swing amplitudes are folded into wobble::wowSwingPerDepth and wobble::flutterSwingPerDepth.
}

void Wobble::resetWowFlutterArrays (int numChannels)
{
    cachedChannels = numChannels;
    wowPhase.assign ((size_t) numChannels, 0.0f);
    flutterPhase.assign ((size_t) numChannels, 0.0f);
    wowDepthSmooth.assign ((size_t) numChannels, juce::SmoothedValue<float> (wowDepthTarget));
    flutterDepthSmooth.assign ((size_t) numChannels, juce::SmoothedValue<float> (flutterDepthTarget));
}

// Registers the four AudioParameterFloat parameters in order. The values come from the FloatSpec fields.
void Wobble::dspCreate()
{
    auto create = [this] (const FloatSpec& s)
    {
        auto* p = new juce::AudioParameterFloat (juce::ParameterID (s.id), s.id, s.min, s.max, s.def);
        treeState->addProcessorParameter (p, nullptr);
        return p;
    };

    wowRateParam     = create (wowRateSpec);
    wowDepthParam    = create (wowDepthSpec);
    flutterRateParam = create (flutterRateSpec);
    flutterDepthParam = create (flutterDepthSpec);

    resetWowFlutterArrays (2);   // stereo until the first block says otherwise
}
} // namespace schmerz::effects
