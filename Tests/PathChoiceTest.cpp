// Build: clang++ -std=c++17 -Wall -Wextra -Werror -I../Source PathChoiceTest.cpp && ./a.out
// Checks the selector-to-key mapping of engine::managers::PathChoiceChain (PathChoiceMath.h, JUCE-free).
#include "engine/managers/PathChoiceMath.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using engine::managers::pathKeyForValue;

int main()
{
    // Selector compare: value >= 0.5 selects key 1, anything below selects key 0.
    assert (pathKeyForValue (0.0f) == 0);
    assert (pathKeyForValue (0.49999f) == 0);
    assert (pathKeyForValue (0.5f) == 1);
    assert (pathKeyForValue (1.0f) == 1);
    // NaN compares false, so it selects key 0.
    assert (pathKeyForValue (std::nanf ("")) == 0);
    std::printf ("PathChoiceTest: all checks passed\n");
    return 0;
}
