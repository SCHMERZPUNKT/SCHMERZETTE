// Mono (stereo-width) math for effects::Mono. JUCE-free.
#pragma once
#include <algorithm>

namespace schmerz::effects::mono
{
// amount: 0 = fully mono, 1 = unchanged stereo.
// Mid/side with a width that is 1/max(amount+1, 2) on both mid and side.
inline void processPair (float& left, float& right, float amount)
{
    const float a    = 1.0f / std::max (amount + 1.0f, 2.0f);
    const float mid  = a * (left + right);
    const float side = (right - left) * a * amount;
    left  = mid - side;
    right = mid + side;
}
} // namespace schmerz::effects::mono
