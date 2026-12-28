// Builds with -DSCHMERZCS_JUCE_TESTS=ON. Instantiates the processor directly, builds the editor, checks that every host parameter has a control,
// drives some controls, and renders the editor to PNGs (full size and half size). Usage: EditorTest <out.png>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "gui/SchmerzEditor.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

template <typename T>
static void collect (juce::Component* c, juce::Array<T*>& out)
{
    if (auto* t = dynamic_cast<T*> (c)) out.add (t);
    for (auto* ch : c->getChildren()) collect (ch, out);
}

static int failures = 0;
#define CHECK(cond) do { if (! (cond)) { std::cout << "FAILED line " << __LINE__ << ": " #cond "\n"; ++failures; } } while (0)

static void snapshot (juce::Component& c, const juce::File& f)
{
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f);
    f.deleteFile();
    juce::FileOutputStream o (f);
    juce::PNGImageFormat().writeImageToStream (img, o);
}

int main (int, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const auto tmpRoot = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("schmerzcs_editor_test");
    tmpRoot.deleteRecursively();

    std::unique_ptr<SchmerzAudioProcessor> p (static_cast<SchmerzAudioProcessor*> (createPluginFilter()));
    schmerz::gui::SchmerzEditor ed (*p, schmerz::presets::PresetStore (tmpRoot));

    juce::Array<schmerz::gui::DialKnob*> knobs;
    juce::Array<schmerz::gui::KeyButton*> keys;
    juce::Array<schmerz::gui::SelectorStrip*> strips;
    collect (&ed, knobs);
    collect (&ed, keys);
    collect (&ed, strips);
    std::cout << "params=" << p->getParameters().size() << " knobs=" << knobs.size() << " keys=" << keys.size() << " strips=" << strips.size() << "\n";
    CHECK (p->getParameters().size() == 26);
    CHECK (knobs.size() == 15);
    CHECK (keys.size() == 10);      // 8 toggles + previous / next
    CHECK (strips.size() == 3);
    CHECK (knobs.size() + (keys.size() - 2) + strips.size() == p->getParameters().size());   // one control per parameter

    // A knob drives its parameter, and the parameter drives the knob.
    auto* drive = p->getValueTreeState()->getParameter ("Drive");
    knobs[0]->setValue (knobs[0]->proportionOfLengthToValue (0.8), juce::sendNotificationSync);
    CHECK (std::abs (drive->getValue() - 0.8f) < 1e-3f);
    drive->setValueNotifyingHost (0.25f);
    CHECK (std::abs ((float) knobs[0]->valueToProportionOfLength (knobs[0]->getValue()) - 0.25f) < 1e-3f);

    // A key drives a bool parameter.
    auto* bypass = p->getValueTreeState()->getParameter ("Bypass");
    CHECK (bypass->getValue() < 0.5f);
    for (auto* k : keys) if (k->getName() == "bypass") k->setToggleState (true, juce::sendNotificationSync);
    CHECK (bypass->getValue() > 0.5f);

    // A selector writes its choice parameter.
    auto* type = p->getValueTreeState()->getParameter ("Type");
    const auto before = type->getValue();
    strips[0]->mouseDown (juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), { 60.0f, 17.0f }, {}, 0, 0, 0, 0, 0, nullptr, nullptr, juce::Time::getCurrentTime(), { 60.0f, 17.0f }, juce::Time::getCurrentTime(), 1, false));
    CHECK (type->getValue() != before);

    // Full size and half size.
    ed.setSize (1440, 676);
    snapshot (ed, juce::File (argv[1]));
    ed.setSize (720, 338);
    snapshot (ed, juce::File (argv[1]).withFileExtension ("").getSiblingFile (juce::File (argv[1]).getFileNameWithoutExtension() + "_half.png"));

    tmpRoot.deleteRecursively();
    std::cout << (failures ? "FAIL" : "PASS") << "\n";
    return failures;
}
