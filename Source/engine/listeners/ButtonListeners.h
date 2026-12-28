// Button listeners. ToggleButtonListener writes a bool parameter from a toggle button's state.
// ChoiceOnOffPComponentListener writes a choice value through a parameter attachment when its button is switched off.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace engine::services { class AppPropertiesService; }

namespace engine::listeners
{

class ToggleButtonListener : public juce::Button::Listener
{
public:
    // param: the toggle's parameter (a bool parameter). settings and settingsKey are optional: when both are set,
    // the new state is also written to the user settings.
    ToggleButtonListener (juce::RangedAudioParameter& param,
                          engine::services::AppPropertiesService* settings = nullptr,
                          juce::String settingsKey = {});

    // When the button state differs from the parameter (value >= 0.5), sets the parameter, notifies its listeners,
    // and stores the state in the user settings when a key is set.
    void buttonClicked (juce::Button*) override;

private:
    juce::RangedAudioParameter& parameter;
    engine::services::AppPropertiesService* appSettings;
    juce::String key;
};

class ChoiceOnOffPComponentListener : public juce::Button::Listener
{
public:
    // attachment: the parameter attachment the choice writes through. choiceValue: the value to write.
    ChoiceOnOffPComponentListener (juce::ParameterAttachment& attachment, int choiceValue);

    // When the button is off, sets the attachment to the choice as a complete gesture.
    void buttonClicked (juce::Button*) override;

private:
    juce::ParameterAttachment& attachment;
    int choice;
};

} // namespace engine::listeners
