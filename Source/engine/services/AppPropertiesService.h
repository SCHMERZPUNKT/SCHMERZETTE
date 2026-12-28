// engine::services::AppPropertiesService: wraps juce::ApplicationProperties (the user settings file).
// Keys: "defaultEditorSize" (size mode) and "defaultColorMode" (colour mode). Values are stored as strings.
// The storage folder, file name and format are not configured here, so the user settings use JUCE's default location.
#pragma once

#include <juce_data_structures/juce_data_structures.h>

namespace engine::services
{

class AppPropertiesService
{
public:
    static constexpr const char* editorSizeKey  = "defaultEditorSize";
    static constexpr const char* editorColorKey = "defaultColorMode";

    virtual ~AppPropertiesService() = default;

    // The user settings file, or nullptr when JUCE cannot open one.
    juce::PropertiesFile* userSettings() { return properties.getUserSettings(); }

    juce::ApplicationProperties properties;
};

} // namespace engine::services
