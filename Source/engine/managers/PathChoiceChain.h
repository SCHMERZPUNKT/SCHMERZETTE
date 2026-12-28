// engine::managers::PathChoiceChain: a chain that runs exactly one of its paths, chosen by a bool selector.
// addMap(key, id) maps a key (0 or 1) to the element id of a path. process() runs the selected child only,
// and prepare() prepares the selected child only. The children's own enable gates are not checked.
// With no selector, or no mapping for the selected key, nothing runs.
#pragma once

#include "EffectsChain.h"
#include "PathChoiceMath.h"
#include <map>

namespace engine::managers
{

class PathChoiceChain : public EffectsChain
{
public:
    // Selector parameter. A bool parameter reads as 0 or 1.
    const juce::AudioProcessorParameter* selector = nullptr;

    // Maps a key (0 or 1) to the element id of the path to run.
    void addMap (int key, int id) { paths[key] = id; }

    void process (juce::AudioBuffer<float>& buffer, const ProcessorInfo& info) override
    {
        if (auto child = selectedPath())
            child->process (buffer, info);
    }

    void prepare() override
    {
        if (auto child = selectedPath())
            child->prepare();
    }

private:
    std::shared_ptr<BaseProcessing> selectedPath() const
    {
        if (selector == nullptr)
            return nullptr;
        const auto it = paths.find (pathKeyForValue (selector->getValue()));
        if (it == paths.end())
            return nullptr;
        for (const auto& entry : elements)
            if (entry->first == it->second)
                return entry->second->effect;
        return nullptr;
    }

    std::map<int, int> paths;   // key -> element id
};

} // namespace engine::managers
