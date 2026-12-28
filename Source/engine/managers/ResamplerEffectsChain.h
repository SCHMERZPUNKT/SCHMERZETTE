// engine::managers::ResamplerEffectsChain: an EffectsChain that runs its children at an oversampled rate.
// This is oversampling, not sample-rate conversion.
//   - Stage count = min(96000 / sampleRate, 4). Zero stages is a pass-through (sample rate above 96 kHz).
//     The working rate is about 2^stages times the sample rate: near 176.4 kHz for 44.1/88.2 kHz input,
//     or 192 kHz for 48/96 kHz input.
//   - Each stage is a 2x half-band equiripple FIR up/down pair (juce::dsp::FilterDesign). The filter
//     constants follow JUCE's public Oversampling: transition 0.10 / 0.12 (halved at stage 0), stopband
//     -90 / -75 dB plus 10 dB per stage.
//   - Children (the chain's elements) run between the up and down passes, at sampleRate * factor and
//     numSamples * factor.
//   - While there is no oversampler yet, process returns without touching the buffer.
// Uses juce::dsp::Oversampling with filterHalfBandFIREquiripple, maximum quality, integer latency off.
// The maximum block size passed to initProcessing is 4096 samples.
#pragma once

#include "EffectsChain.h"
#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <memory>
#include <vector>

namespace engine::managers
{

class ResamplerEffectsChain : public EffectsChain
{
public:
    // Rebuilds the oversampler when the sample rate or channel count changes, upsamples the buffer,
    // runs the chain at the oversampled rate (EffectsChain::process), then downsamples.
    void process (juce::AudioBuffer<float>& buffer, const ProcessorInfo& info) override
    {
        if (info.numChannels == 0)
            return;

        if (oversampling == nullptr
            || ! juce::approximatelyEqual (info.sampleRate, oversamplingSampleRate)
            || info.numChannels != oversamplingChannels)
            initOversampling (info.sampleRate, info.numChannels);

        if (oversampling == nullptr)
            return;

        juce::dsp::AudioBlock<float> block (buffer);
        auto upsampled = oversampling->processSamplesUp (block);

        ProcessorInfo inner = info;
        inner.sampleRate = info.sampleRate * (double) oversampling->getOversamplingFactor();
        inner.numSamples = (int) upsampled.getNumSamples();

        const auto numChannels = (int) upsampled.getNumChannels();
        for (int ch = 0; ch < numChannels; ++ch)
            innerChannels[(size_t) ch] = upsampled.getChannelPointer ((size_t) ch);

        juce::AudioBuffer<float> innerBuffer (innerChannels.data(), numChannels, (int) upsampled.getNumSamples());
        EffectsChain::process (innerBuffer, inner);

        oversampling->processSamplesDown (block);
    }

private:
    // Stage count = min(96000 / sampleRate, 4), so the working rate is about 176.4 or 192 kHz.
    // Zero stages is the pass-through case (sampleRate above 96 kHz).
    void initOversampling (double sampleRate, unsigned int numChannels)
    {
        if (sampleRate <= 0.0)
            return;

        const auto stages = (size_t) std::min (96000.0 / sampleRate, 4.0);
        oversampling = std::make_unique<juce::dsp::Oversampling<float>> (
            numChannels, stages, juce::dsp::Oversampling<float>::FilterType::filterHalfBandFIREquiripple,
            true, false);
        oversampling->initProcessing (0x1000);
        oversampling->reset();

        oversamplingSampleRate = sampleRate;
        oversamplingChannels   = numChannels;
        innerChannels.assign (numChannels, nullptr);   // channel pointers for the inner buffer (no audio-thread allocation)
    }

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    std::vector<float*>                             innerChannels;
    double       oversamplingSampleRate = 0.0;
    unsigned int oversamplingChannels   = 0;
};

} // namespace engine::managers
