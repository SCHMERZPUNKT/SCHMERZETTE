#include "BaseProcessing.h"

namespace engine
{

// Members (formatters, shared_ptr) are destroyed automatically.
BaseProcessing::~BaseProcessing() = default;

void BaseProcessing::create (juce::AudioProcessor& processor,
                             const std::shared_ptr<services::ParametersTreeStateService>& pts,
                             const std::shared_ptr<services::AppPropertiesService>& aps,
                             int id)
{
    if (created)
        return;

    appProperties = aps;
    elementId     = id;
    treeState     = pts;
    created       = true;  // set before the hook call
    onCreate (processor);
}

// The base class has no body; EffectsChain, DryWetChain and Dsp override it.
void BaseProcessing::onCreate (juce::AudioProcessor&) {}

void BaseProcessing::startPanic() { panicking = true; }

void BaseProcessing::panic() {}

void BaseProcessing::prepare() {}

unsigned int BaseProcessing::prepareToPlay (double, unsigned int blockSize) { return blockSize; }

void BaseProcessing::linkListeners (const std::shared_ptr<services::AppPropertiesService>&) {}

void BaseProcessing::unlinkListeners() {}

} // namespace engine
