// The five distortion types selected by "Distortion_Type", in choice order:
// 0 Tube, 1 Diode, 2 SoftClip, 3 Saturator, 4 Downsample. JUCE-free.
// Each shaper works in place on numChannels x numSamples floats, with the smoothed drive as `amount`.
#pragma once
#include "distortion/Curves.h"
#include "distortion/Downsample.h"
#include <memory>
#include <vector>

namespace schmerz::distortion
{
class Shaper
{
public:
    virtual ~Shaper() = default;
    virtual void distort (float* const* channels, int numChannels, int numSamples, float amount, double sampleRate) = 0;
};

// Curve shapers: apply a per-sample curve from Curves.h to every sample.
template <float (*Curve) (float, float)>
class CurveShaper final : public Shaper
{
public:
    void distort (float* const* channels, int numChannels, int numSamples, float amount, double) override
    {
        for (int ch = 0; ch < numChannels; ++ch)
            for (int n = 0; n < numSamples; ++n)
                channels[ch][n] = Curve (channels[ch][n], amount);
    }
};

using Tube      = CurveShaper<&tube>;
using Diode     = CurveShaper<&diode>;
using SoftClip  = CurveShaper<&softClip>;
using Saturator = CurveShaper<&saturator>;

// Sample-rate reduction with quantisation. The stateful sample-and-hold lives in Downsample.h.
class DownsampleShaper final : public Shaper
{
public:
    void distort (float* const* channels, int numChannels, int numSamples, float amount, double sampleRate) override
    {
        core.process (channels, numChannels, numSamples, amount, sampleRate);
    }

private:
    Downsample core;
};

// Index order matches the choice parameter's string list.
inline std::vector<std::unique_ptr<Shaper>> makeShapers()
{
    std::vector<std::unique_ptr<Shaper>> v;
    v.push_back (std::make_unique<Tube>());
    v.push_back (std::make_unique<Diode>());
    v.push_back (std::make_unique<SoftClip>());
    v.push_back (std::make_unique<Saturator>());
    v.push_back (std::make_unique<DownsampleShaper>());
    return v;
}
} // namespace schmerz::distortion
