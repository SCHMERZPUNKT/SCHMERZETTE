// "Downsample" distortion: sample-rate reduction with fixed-point quantisation.
// JUCE-free so it can be unit-tested.
//
// Per channel, a counter advances every sample. When the counter reaches a period (in samples),
// the counter resets and the input sample is quantised and held. Samples between triggers
// output the held value. Trigger samples themselves pass through unchanged.
#pragma once
#include <cmath>
#include <cstdint>
#include <vector>

namespace schmerz::distortion
{
class Downsample
{
public:
    // Rate the period is measured against.
    static constexpr float referenceRate = 176400.0f;

    // Bit depth of the fixed-point quantiser.
    float bitDepth = 32.0f;

    // channels: one pointer per channel, numSamples each. amount: smoothed drive, 0 = pass-through.
    void process (float* const* channels, int numChannels, int numSamples, float amount, double sampleRate)
    {
        if (numChannels != channelCount)
        {
            // Channel count changed: resize and clear both state arrays.
            channelCount = numChannels;
            counter.assign ((size_t) numChannels, 0);
            held.assign ((size_t) numChannels, 0.0f);
        }

        // Period in samples, computed in double precision.
        const double period = (amount * 45.0) * (static_cast<float> (sampleRate) / referenceRate);
        const float  scale  = std::pow (2.0f, bitDepth - 1.0f);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            for (int n = 0; n < numSamples; ++n)
            {
                float& sample = channels[ch][n];
                const int count = ++counter[(size_t) ch];

                if (period <= (double) count)
                {
                    counter[(size_t) ch] = 0;
                    held[(size_t) ch] = quantise (sample, scale);   // output stays the input sample
                }
                else
                {
                    sample = held[(size_t) ch];
                }
            }
        }
    }

    // Truncate toward zero, saturating like a float-to-int conversion, then rescale.
    static float quantise (float x, float scale)
    {
        const float scaled = x * scale;
        if (std::isnan (scaled)) return 0.0f;
        const float clamped = std::fmin (std::fmax (scaled, -2147483648.0f), 2147483647.0f);
        return std::trunc (clamped) / scale;
    }

private:
    int channelCount = -1;   // -1 forces the first call to size the state
    std::vector<int>   counter;
    std::vector<float> held;
};
} // namespace schmerz::distortion
