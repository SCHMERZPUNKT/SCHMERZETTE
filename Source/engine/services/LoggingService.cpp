#include "LoggingService.h"

#include <cstdio>

namespace engine::services
{

namespace detail
{
void emitLogLine (const juce::String& line)
{
    // Uses the current JUCE logger if one is set, otherwise writes the line to stderr.
    if (juce::Logger::getCurrentLogger() != nullptr)
        juce::Logger::writeToLog (line);
    else
    {
        std::fputs (line.toRawUTF8(), stderr);
        std::fputs ("\n", stderr);
        std::fflush (stderr);
    }
}
} // namespace detail

void LoggingService::writeError (const juce::String& message, const juce::String& tag)
{
    // Prefix: " [ERROR] - " when tag is empty, else " [ERROR][" + tag + "] - ".
    const juce::String prefix = tag.isEmpty() ? juce::String (" [ERROR] - ")
                                              : " [ERROR][" + tag + "] - ";

    const auto now = juce::Time::getCurrentTime().toString (true, true);   // TODO: confirm the log timestamp format

    detail::emitLogLine (now + prefix + message);
}

} // namespace engine::services
