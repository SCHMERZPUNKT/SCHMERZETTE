#include "EffectsChain.h"

namespace engine::managers
{

void EffectsChain::process (juce::AudioBuffer<float>& buffer, const ProcessorInfo& info)
{
    for (auto& entry : elements)
    {
        const auto& element = *entry->second;

        // Run iff param == nullptr || flag != (param->value >= 0.5).
        const bool enabled = element.param == nullptr
                          || element.flag != (element.param->getValue() >= 0.5f);

        if (enabled)
            element.effect->process (buffer, info);
    }
}

unsigned int EffectsChain::prepareToPlay (double sampleRate, unsigned int blockSize)
{
    for (auto& entry : elements)
        entry->second->effect->prepareToPlay (sampleRate, blockSize);
    return blockSize;
}

void EffectsChain::prepare()
{
    for (auto& entry : elements)
    {
        auto& effect = entry->second->effect;
        if (effect->panicking)
        {
            effect->panic();
            effect->panicking = false;
        }
        effect->prepare();
    }
}

void EffectsChain::unlinkListeners()
{
    for (auto& entry : elements)
    {
        auto& effect = entry->second->effect;
        effect->unlinkListeners();
        effect->listenersLinked = false;
    }
}

void EffectsChain::linkListeners (const std::shared_ptr<services::AppPropertiesService>& props)
{
    for (auto& entry : elements)
    {
        auto& effect = entry->second->effect;
        if (! effect->listenersLinked)
        {
            effect->linkListeners (props);
            effect->listenersLinked = true;
        }
    }
}

void EffectsChain::startPanic()
{
    for (auto& entry : elements)
        entry->second->effect->startPanic();
}

int EffectsChain::getProcessType() const { return 0; }

void EffectsChain::createElement (juce::AudioProcessor& processor)
{
    for (auto& entry : elements)
        entry->second->effect->create (processor, treeState, appProperties, entry->first);
}

// Only the element list is updated.
void EffectsChain::insert (int index, int id, const std::shared_ptr<EffectsChainElement>& element)
{
    auto entry = std::make_shared<Entry> (id, element);
    elements.insert (elements.begin() + index, std::move (entry));
}

} // namespace engine::managers
