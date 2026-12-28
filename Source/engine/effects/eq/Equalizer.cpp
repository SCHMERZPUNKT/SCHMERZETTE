// Coefficient math for the parametric EQ. Band types are documented on updateBands.
#include "Equalizer.h"
#include <cmath>

namespace engine::effects::eq
{

namespace
{
    // Float literals for pi and 2*pi.
    constexpr float kPi    = 3.1415927f;
    constexpr float kTwoPi = 6.2831855f;

    // RBJ amplitude A = sqrt(max(gain, 1e-15)) for the shelf and peak types (1, 2, 3).
    float amplitudeFromGain (float gain)
    {
        const float floor = std::pow (10.0f, -15.0f);
        return std::sqrt (floor <= gain ? gain : floor);
    }

    // Second-order low-pass biquad with 1/Q given as invQ, from the form used by types 4 and 6:
    //   K' = 1/tan(pi f / fs), n = 1 / (1 + K' invQ + K'^2)
    //   b = {n, 2n, n}, a = {1, 2(1 - K'^2) n, (1 - K' invQ + K'^2) n}
    juce::dsp::IIR::Coefficients<float>::Ptr lowPassBiquad (float kInv, float invQ)
    {
        const float n = 1.0f / (1.0f + kInv * invQ + kInv * kInv);
        return new juce::dsp::IIR::Coefficients<float> (n, 2.0f * n, n,
                                                        1.0f, 2.0f * (1.0f - kInv * kInv) * n,
                                                        (1.0f - kInv * invQ + kInv * kInv) * n);
    }

    // Second-order high-pass biquad (type 7 and the type 0 form), K = tan(pi f / fs), invQ = 1/Q:
    //   n = 1 / (1 + K invQ + K^2); b = {n, -2n, n}; a = {1, 2(K^2 - 1) n, (1 - K invQ + K^2) n}
    juce::dsp::IIR::Coefficients<float>::Ptr highPassBiquad (float K, float invQ)
    {
        const float n = 1.0f / (1.0f + K * invQ + K * K);
        return new juce::dsp::IIR::Coefficients<float> (n, -2.0f * n, n,
                                                        1.0f, 2.0f * (K * K - 1.0f) * n,
                                                        (1.0f - K * invQ + K * K) * n);
    }
}

void Equalizer::dspCreate()
{
    if (settings != nullptr)
        updateBands (settings->bands);
}

// For each filter, one ProcessContextReplacing over the whole block. Each ProcessorDuplicator keeps
// one direct-form state per channel.
void Equalizer::dspProcess (juce::AudioBuffer<float>& buffer, const ProcessorInfo&)
{
    if (buffer.getNumChannels() == 0 || filters.size() == 0)
        return;

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> context (block);

    for (auto* filter : filters)
        filter->process (context);
}

// Builds the filters with updateBands only when there are none yet, then prepares each filter.
// Consequence: after the first build, a later sample-rate change does not recompute the
// coefficients; they stay at the rate of the first build.
void Equalizer::dspAfterUpdateProcessSpec()
{
    if (filters.size() == 0)
    {
        if (settings != nullptr)
            updateBands (settings->bands);
        if (filters.size() == 0)
            return;
    }

    for (auto* filter : filters)
        filter->prepare (spec);
}

// Band types (Band::type; K = tan(pi f / fs); q = Band::q; gain = Band::gain, linear):
//   0 high-pass, 2nd order:  n = 1/(1 + K/q + K^2); b = {n, -2n, n}; a = {1, 2(K^2-1)n, (1 - K/q + K^2)n}
//   1 low shelf (RBJ):       A = sqrt(gain); beta = sin(w) sqrt(A) / q; w = 2 pi f / fs
//                            b = {A((A+1) - (A-1)c + beta), 2A((A-1) - (A+1)c), A((A+1) - (A-1)c - beta)}
//                            a = {(A+1) + (A-1)c + beta, -2((A-1) + (A+1)c), (A+1) + (A-1)c - beta}
//   2 peak (RBJ):            A = sqrt(gain); alpha = sin(w)/(2q)
//                            b = {1 + alpha A, -2c, 1 - alpha A}; a = {1 + alpha/A, -2c, 1 - alpha/A}
//   3 high shelf (RBJ):      as type 1 with b = {A((A+1) + (A-1)c + beta), -2A((A-1) + (A+1)c), A((A+1) + (A-1)c - beta)}
//                            a = {(A+1) - (A-1)c + beta, 2((A-1) - (A+1)c), (A+1) - (A-1)c - beta}
//   4 low-pass, 2nd order:   K' = 1/K; n = 1/(1 + K'/q + K'^2); b = {n, 2n, n}; a = {1, 2(1-K'^2)n, (1-K'/q+K'^2)n}
//   5 low-pass, 1st order:   b = {K, K}; a = {K+1, K-1}
//   6 Butterworth low-pass of order N = Band::flags as a signed int (N < 1 gives nothing):
//       odd N (bit 0 set): first-order section (type 5 form) plus floor(N/2) biquads with theta_k = (k+1) pi / N
//       even N:            N/2 biquads with theta_k = (2k+1) pi / (2N)
//       each biquad is the type-4 form with 1/q = 2 cos(theta_k)
//   7 Butterworth high-pass of order N = Band::flags, same angles as type 6: the first-order section is
//       b = {1, -1}, a = {K+1, K-1} (K = tan, not inverted) and each biquad is the type-0 form with 1/q = 2 cos(theta_k).
//   Types >= 8 and disabled bands add nothing.
//
// Shelf and peak amplitude: A = sqrt(max(gain, 1e-15)). The lower bound 1e-15 is the same amplitude as
// JUCE's minimumDecibels = -300 dB. JUCE's makeLowShelf also clamps the frequency to >= 2 Hz; this code does
// not, so only bands below 2 Hz can differ from JUCE's shelves.
//
// Storage. Let N be the number of coefficient sets built here and E the number of filters already in `filters`:
//   N == 0           returns with the filters untouched.
//   i < min(N, E)    the existing filter's coefficients are overwritten in place. Its state is kept and it is not prepared.
//   N > E            the extra filters are appended and every filter is prepared (state reset).
//   N < E            the extra existing filters are NOT removed and keep their old coefficients.
void Equalizer::updateBands (const std::vector<std::shared_ptr<Band>>& bands)
{
    const double sr = spec.sampleRate;
    if (sr <= 0.0)
        return;

    std::vector<juce::dsp::IIR::Coefficients<float>::Ptr> sets;

    for (const auto& bandPtr : bands)
    {
        if (bandPtr == nullptr || ! bandPtr->enabled)
            continue;

        const Band& band = *bandPtr;
        const float f    = band.frequency;
        const float q    = band.q;
        const float fs   = (float) sr;

        switch (band.type)
        {
            case 0:
            {
                const float K = std::tan (kPi * f / fs);
                const float n = 1.0f / (1.0f + K / q + K * K);
                sets.push_back (new juce::dsp::IIR::Coefficients<float> (n, -2.0f * n, n,
                                                                    1.0f, 2.0f * (K * K - 1.0f) * n,
                                                                    (1.0f - K / q + K * K) * n));
                break;
            }

            case 1:
            case 3:
            {
                const float A     = amplitudeFromGain (band.gain);
                const float w     = (f * kTwoPi) / fs;
                const float s     = std::sin (w);
                const float c     = std::cos (w);
                const float beta  = s * std::sqrt (A) / q;   // 2 sqrt(A) alpha
                const float Am1   = A - 1.0f;
                const float Ap1   = A + 1.0f;

                if (band.type == 1)   // low shelf
                    sets.push_back (new juce::dsp::IIR::Coefficients<float> (A * (Ap1 - Am1 * c + beta),
                                                                        2.0f * A * (Am1 - Ap1 * c),
                                                                        A * (Ap1 - Am1 * c - beta),
                                                                        Ap1 + Am1 * c + beta,
                                                                        -2.0f * (Am1 + Ap1 * c),
                                                                        Ap1 + Am1 * c - beta));
                else                  // high shelf
                    sets.push_back (new juce::dsp::IIR::Coefficients<float> (A * (Ap1 + Am1 * c + beta),
                                                                        -2.0f * A * (Am1 + Ap1 * c),
                                                                        A * (Ap1 + Am1 * c - beta),
                                                                        Ap1 - Am1 * c + beta,
                                                                        2.0f * (Am1 - Ap1 * c),
                                                                        Ap1 - Am1 * c - beta));
                break;
            }

            case 2:
            {
                const float A     = amplitudeFromGain (band.gain);
                const float w     = (f * kTwoPi) / fs;
                const float c     = std::cos (w);
                const float alpha = std::sin (w) / (2.0f * q);
                sets.push_back (new juce::dsp::IIR::Coefficients<float> (1.0f + alpha * A, -2.0f * c, 1.0f - alpha * A,
                                                                    1.0f + alpha / A, -2.0f * c, 1.0f - alpha / A));
                break;
            }

            case 4:
            {
                const float kInv = 1.0f / std::tan (kPi * f / fs);
                sets.push_back (lowPassBiquad (kInv, 1.0f / q));
                break;
            }

            case 5:
            {
                const float K = std::tan (kPi * f / fs);
                sets.push_back (new juce::dsp::IIR::Coefficients<float> (K, K, K + 1.0f, K - 1.0f));
                break;
            }

            case 6:
            case 7:
            {
                // Signed order: N < 1 adds nothing.
                const int order = (int) band.flags;
                if (order < 1)
                    break;

                const bool highPass = band.type == 7;
                const float K    = std::tan (kPi * f / fs);
                const float kInv = 1.0f / K;

                if ((order & 1) != 0)   // odd order: first-order section
                {
                    if (highPass)
                        sets.push_back (new juce::dsp::IIR::Coefficients<float> (1.0f, -1.0f, K + 1.0f, K - 1.0f));
                    else
                        sets.push_back (new juce::dsp::IIR::Coefficients<float> (K, K, K + 1.0f, K - 1.0f));
                }

                for (int k = 0; k < (order >> 1); ++k)
                {
                    const double theta = (order & 1) != 0
                                             ? ((double) k + 1.0) * 3.141592653589793 / (double) order
                                             : (2.0 * (double) k + 1.0) * 3.141592653589793 / (2.0 * (double) order);
                    const float invQ = (float) (2.0 * std::cos (theta));
                    sets.push_back (highPass ? highPassBiquad (K, invQ) : lowPassBiquad (kInv, invQ));
                }
                break;
            }

            default:
                break;   // types >= 8 (and negative types): nothing
        }
    }

    if (sets.empty())
        return;   // zero coefficient sets leave the filter array untouched

    const int existing = filters.size();
    const int count    = (int) sets.size();
    const int shared   = existing < count ? existing : count;

    // Overwrite the coefficient values of the shared filters in place. Their per-channel state is kept.
    // A ProcessorDuplicator's per-channel filters hold the Coefficients object itself, so the values must be
    // copied into it; replacing the state pointer would not reach the audio path.
    for (int i = 0; i < shared; ++i)
        *filters[i]->state = *sets[(size_t) i];

    if (count > existing)
    {
        for (int i = existing; i < count; ++i)
            addFilter (sets[(size_t) i]);

        for (auto* filter : filters)
            filter->prepare (spec);
    }
}

void Equalizer::addFilter (juce::dsp::IIR::Coefficients<float>::Ptr coefficients)
{
    auto filter = std::make_unique<Filter>();
    filter->state = coefficients;
    filters.add (filter.release());
}

} // namespace engine::effects::eq
