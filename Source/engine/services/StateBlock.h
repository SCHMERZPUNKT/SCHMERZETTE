// Framing for plugin state. A state block starts with the magic "VC2!", a little-endian payload length,
// then the XML text of the tree state, and ends with a zero byte.
//   bytes 0..3  magic "VC2!"
//   bytes 4..7  payload length in bytes, little-endian int, equal to the XML byte count
//   bytes 8..   the XML text (XmlElement::writeTo, default TextFormat)
//   last byte   0
#pragma once

#include <juce_core/juce_core.h>
#include <cstring>

namespace engine::services::state
{

inline constexpr char magic[4] { 'V', 'C', '2', '!' };

// Frames an XML string as a VC2! block.
inline juce::MemoryBlock encode (const juce::String& xmlText)
{
    const auto utf8 = xmlText.toStdString();

    juce::MemoryOutputStream out;
    out.write (magic, sizeof (magic));
    out.writeInt ((int) utf8.size());
    out.write (utf8.data(), utf8.size());
    out.writeByte (0);

    return juce::MemoryBlock (out.getData(), out.getDataSize());
}

// Returns the XML text of a VC2! block. Empty when the block is not VC2!, is too short, has no payload,
// or its first payload byte is zero. Otherwise the text is min(length, size - 8) bytes long.
inline juce::String decode (const void* data, int size)
{
    if (data == nullptr || size <= 8 || std::memcmp (data, magic, sizeof (magic)) != 0)
        return {};

    const auto* bytes = static_cast<const char*> (data);
    const int payload = (int) juce::ByteOrder::littleEndianInt (bytes + 4);
    if (payload <= 0 || bytes[8] == 0)
        return {};

    const int available = size - 8;
    const int count     = payload < available ? payload : available;
    return juce::String::fromUTF8 (bytes + 8, count);
}

} // namespace engine::services::state
