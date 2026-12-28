// Round trip for the state code in engine/services. Needs juce_core and juce_data_structures only.
// Exits non-zero on the first failed check.
#include <juce_data_structures/juce_data_structures.h>
#include "engine/services/StateBlock.h"
#include <cstdio>
#include <cstdlib>

static int checks = 0;
#define CHECK(cond) do { ++checks; if (!(cond)) { std::printf ("FAILED line %d: %s\n", __LINE__, #cond); std::exit (1); } } while (0)

// A tree shaped like a saved state: root "SchmerzState", PARAM children with id and value.
static juce::ValueTree makeTree()
{
    juce::ValueTree root ("SchmerzState");
    const char* ids[] = { "Input Gain", "Output Gain", "Drive", "Enable Cassette", "Global Dry/Wet" };
    const double values[] = { 0.0, -3.5, 0.25, 1.0, 0.75 };
    for (int i = 0; i < 5; ++i)
    {
        juce::ValueTree p ("PARAM");
        p.setProperty ("id", ids[i], nullptr);
        p.setProperty ("value", values[i], nullptr);
        root.appendChild (p, nullptr);
    }
    return root;
}

static double paramValue (const juce::ValueTree& root, const char* id)
{
    for (int i = 0; i < root.getNumChildren(); ++i)
        if (root.getChild (i).getProperty ("id").toString() == id)
            return (double) root.getChild (i).getProperty ("value");
    return -999.0;
}

int main()
{
    // 1. VC2! block: framing, length field, trailing zero, and the rejection rules.
    {
        const juce::String xml = "<SignalChain><PARAM id=\"Drive\" value=\"0.25\"/></SignalChain>";
        const auto block = engine::services::state::encode (xml);
        const auto* b = static_cast<const unsigned char*> (block.getData());
        CHECK (block.getSize() == 8 + (size_t) xml.getNumBytesAsUTF8() + 1);
        CHECK (b[0] == 'V' && b[1] == 'C' && b[2] == '2' && b[3] == '!');
        CHECK ((int) juce::ByteOrder::littleEndianInt (b + 4) == xml.getNumBytesAsUTF8());
        CHECK (b[block.getSize() - 1] == 0);
        CHECK (engine::services::state::decode (block.getData(), (int) block.getSize()) == xml);

        CHECK (engine::services::state::decode (block.getData(), 8).isEmpty());   // too short
        auto bad = block;
        static_cast<unsigned char*> (bad.getData())[0] = 'X';
        CHECK (engine::services::state::decode (bad.getData(), (int) bad.getSize()).isEmpty());   // bad magic
        auto zero = block;
        static_cast<unsigned char*> (zero.getData())[8] = 0;
        CHECK (engine::services::state::decode (zero.getData(), (int) zero.getSize()).isEmpty()); // empty payload
    }

    // 2. get/setState path without the processor: tree -> XML -> VC2! -> XML -> tree keeps every value.
    {
        const auto tree  = makeTree();
        const auto xml   = tree.createXml();
        const auto block = engine::services::state::encode (xml->toString (juce::XmlElement::TextFormat()));

        const auto parsed = juce::XmlDocument::parse (engine::services::state::decode (block.getData(), (int) block.getSize()));
        CHECK (parsed != nullptr);
        const auto back = juce::ValueTree::fromXml (*parsed);
        CHECK (back.getType().toString() == "SchmerzState");
        CHECK (back.isEquivalentTo (tree));
        CHECK (paramValue (back, "Output Gain") == -3.5);
        CHECK (paramValue (back, "Drive") == 0.25);
    }

    std::printf ("engine state round trip ok (%d checks)\n", checks);
    return 0;
}
