// Base classes for parameter attachments. Not used by the plugin yet.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>

namespace engine::listeners
{

class BaseAttachment
{
public:
    virtual ~BaseAttachment() = default;
};

class BaseSliderAttachment : public BaseAttachment {};
class BaseButtonAttachment : public BaseAttachment {};

struct BaseAttachmentHelper
{
    // TODO: slider and button attachment factories
};

} // namespace engine::listeners
