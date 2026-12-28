// engine::managers::EffectsChain: an ordered list of processing elements. Each element wraps a
// BaseProcessing (a leaf effect or a nested chain) plus a parameter and a flag, and the chain
// walks them in order on every block.
#pragma once

#include "../BaseProcessing.h"
#include <array>
#include <memory>
#include <utility>
#include <vector>

namespace engine::managers
{

// One element of a chain.
//   effect: the processor to run.
//   param:  optional enable toggle. Null means the element always runs.
//   flag:   inverts the gate when true. Always false in this build.
// The element runs when param is null, or when flag differs from (param value >= 0.5).
struct EffectsChainElement
{
    std::shared_ptr<BaseProcessing>      effect;
    const juce::AudioProcessorParameter* param = nullptr;   // enable toggle (AudioParameterBool)
    bool                                 flag  = false;     // inverts the gate when true
};

class EffectsChain : public BaseProcessing
{
public:
    using Entry    = std::pair<int, std::shared_ptr<EffectsChainElement>>;
    using Elements = std::vector<std::shared_ptr<Entry>>;

    // Runs each element in order, gated as described on EffectsChainElement. With every flag false this means:
    // an element whose enable toggle is off (value < 0.5) is skipped (bypassed); one without a toggle always runs.
    void process (juce::AudioBuffer<float>& buffer, const ProcessorInfo& info) override;

    unsigned int prepareToPlay (double sampleRate, unsigned int blockSize) override;

    // For each effect: if its panic flag is set, call panic() and clear the flag; then prepare().
    void prepare() override;

    // Unlinks the listeners of each effect and clears its listenersLinked flag.
    void unlinkListeners() override;
    // For each effect whose listenersLinked flag is clear: link its listeners, then set the flag.
    void linkListeners (const std::shared_ptr<services::AppPropertiesService>& props) override;

    void startPanic() override;
    // A chain is not a leaf, so this returns 0.
    int getProcessType() const override;

    // For each element: create it with the processor, tree state, application properties and element id.
    void createElement (juce::AudioProcessor& processor);

protected:
    // Creating a chain creates its children.
    void onCreate (juce::AudioProcessor& processor) override { createElement (processor); }

public:
    // TODO: not implemented yet. Intended to append one record per element, recursing into nested chains.
    void createChainElementsDefinitionList (juce::Array<std::array<int, 4>>& definitions);

    // Inserts a new element at `index` with the given id.
    void insert (int index, int id, const std::shared_ptr<EffectsChainElement>& element);

    // TODO: not implemented yet.
    void removeElementByIndex (int index);

    Elements elements;
};

} // namespace engine::managers
