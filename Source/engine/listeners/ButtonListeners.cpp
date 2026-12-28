#include "ButtonListeners.h"
#include "engine/services/AppPropertiesService.h"

namespace engine::listeners
{

ToggleButtonListener::ToggleButtonListener (juce::RangedAudioParameter& p,
                                            engine::services::AppPropertiesService* settings,
                                            juce::String settingsKey)
    : parameter (p), appSettings (settings), key (std::move (settingsKey))
{
}

void ToggleButtonListener::buttonClicked (juce::Button* button)
{
    const bool state   = button->getToggleState();
    const bool current = parameter.getValue() >= 0.5f;
    if (state == current)
        return;

    const float value = state ? 1.0f : 0.0f;
    parameter.setValue (value);
    parameter.sendValueChangedMessageToListeners (value);

    if (appSettings != nullptr && key.isNotEmpty())
        if (auto* settings = appSettings->userSettings())
            settings->setValue (key, state);
}

ChoiceOnOffPComponentListener::ChoiceOnOffPComponentListener (juce::ParameterAttachment& a, int choiceValue)
    : attachment (a), choice (choiceValue)
{
}

void ChoiceOnOffPComponentListener::buttonClicked (juce::Button* button)
{
    if (! button->getToggleState())
        attachment.setValueAsCompleteGesture ((float) choice);
}

} // namespace engine::listeners
