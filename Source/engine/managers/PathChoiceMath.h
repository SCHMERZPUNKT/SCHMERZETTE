// Pure (JUCE-free) part of engine::managers::PathChoiceChain, so it can be tested without JUCE.
// The bool selector's value is compared with 0.5. A NaN value gives key 0, because the comparison is false.
#pragma once

namespace engine::managers
{

inline int pathKeyForValue (float selectorValue)
{
    return selectorValue >= 0.5f ? 1 : 0;
}

} // namespace engine::managers
