// engine::services::LoggingService: writes error lines to the log.
#pragma once

#include <juce_core/juce_core.h>

namespace engine::services
{

class LoggingService
{
public:
    // Line format: "<time> [ERROR][<tag>] - <message>", or "<time> [ERROR] - <message>" when tag is empty.
    // Goes to juce::Logger::currentLogger when one is set, otherwise to stderr with a newline and flush.
    void writeError (const juce::String& message, const juce::String& tag);
};

namespace detail
{
// Shared sink for the service log lines (LoggingService uses this route).
void emitLogLine (const juce::String& line);
}

} // namespace engine::services
