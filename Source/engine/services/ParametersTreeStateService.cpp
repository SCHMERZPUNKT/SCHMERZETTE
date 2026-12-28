#include "ParametersTreeStateService.h"

namespace engine::services
{

void ParametersTreeStateService::addProcessorParameter (juce::RangedAudioParameter* param,
                                                        const std::shared_ptr<helpers::audio_parameter::BaseRandomizeParameter>& randomize)
{
    if (param == nullptr)
        return;

    // Randomizers are keyed by the parameter's id.
    if (randomize != nullptr)
        randomizers[param->getParameterID()] = randomize;

    processorParameters.emplace_back (param);
}

void ParametersTreeStateService::addAttachment (const std::shared_ptr<listeners::BaseAttachment>& attachment)
{
    attachments.push_back (attachment);
}

// Builds the AudioProcessorValueTreeState from the registered parameters.
void ParametersTreeStateService::initialise (juce::AudioProcessor& processor)
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    for (auto& p : processorParameters)
        layout.add (std::move (p));
    processorParameters.clear();

    // The state type "SchmerzState" is also the root tag of the saved state XML.
    valueTreeState = std::make_unique<juce::AudioProcessorValueTreeState> (processor, nullptr, stateType, std::move (layout));
}

void ParametersTreeStateService::updateValueTreeState (const juce::ValueTree& newState)
{
    if (valueTreeState)
        valueTreeState->replaceState (newState);
}

} // namespace engine::services
