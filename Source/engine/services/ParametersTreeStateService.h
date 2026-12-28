// engine::services::ParametersTreeStateService: owns the processor's parameters and the juce::AudioProcessorValueTreeState.
// Collects parameters before the state is built, keeps optional randomizers keyed by parameter id, and keeps attachments.
// The state type is "SchmerzState". No tag-name or tree repair runs on load.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <map>
#include <memory>
#include <vector>

namespace engine::listeners { class BaseAttachment; }

namespace engine::helpers::audio_parameter { class BaseRandomizeParameter; }

namespace engine::services
{

class ParametersTreeStateService
{
public:
    ParametersTreeStateService() = default;
    virtual ~ParametersTreeStateService() = default;

    // Takes ownership of `param`. `randomize` may be null.
    void addProcessorParameter (juce::RangedAudioParameter* param,
                                const std::shared_ptr<helpers::audio_parameter::BaseRandomizeParameter>& randomize);

    void addAttachment (const std::shared_ptr<listeners::BaseAttachment>& attachment);

    static constexpr const char* stateType = "SchmerzState";

    // Builds valueTreeState from every parameter registered so far (ownership moves into the processor through JUCE).
    // Call once, after the chain has been created.
    void initialise (juce::AudioProcessor& processor);

    // Replaces the state with newState.
    // TODO: merging children by their "id" property, and honouring the "LockParamName" property, is not implemented yet.
    void updateValueTreeState (const juce::ValueTree& newState);

    juce::ValueTree copyState() const { return valueTreeState ? valueTreeState->copyState() : juce::ValueTree(); }

    std::unique_ptr<juce::AudioProcessorValueTreeState> valueTreeState;

    std::vector<std::unique_ptr<juce::RangedAudioParameter>> processorParameters;
    std::map<juce::String, std::shared_ptr<helpers::audio_parameter::BaseRandomizeParameter>> randomizers;
    std::vector<std::shared_ptr<listeners::BaseAttachment>> attachments;
};

} // namespace engine::services
