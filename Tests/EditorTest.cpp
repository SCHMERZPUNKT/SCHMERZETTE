// Builds with -DSCHMERZETTE_JUCE_TESTS=ON. Instantiates the processor directly, builds the editor, checks that every host parameter has a control,
// drives some controls, and renders the editor to PNGs (full size and half size). Usage: EditorTest <out.png> [<screenshot.png>]
// With a second path it also writes a clean screenshot first (defaults, some audio playing so the meters read), as used in the README.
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

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const auto tmpRoot = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("schmerzette_editor_test");
    tmpRoot.deleteRecursively();

    std::unique_ptr<SchmerzAudioProcessor> p (static_cast<SchmerzAudioProcessor*> (createPluginFilter()));
    schmerz::gui::SchmerzEditor ed (*p, schmerz::presets::PresetStore (tmpRoot));

    if (argc > 2)
    {
        p->setRateAndBufferSizeDetails (48000.0, 512);   // a host does this before prepareToPlay
        p->prepareToPlay (48000.0, 512);
        juce::AudioBuffer<float> audio (2, 512);
        for (int b = 0; b < 120; ++b)
        {
            for (int i = 0; i < 512; ++i)
                for (int ch = 0; ch < 2; ++ch) audio.setSample (ch, i, 0.09f * std::sin (0.058f * (float) (b * 512 + i)));
            juce::MidiBuffer midi;
            p->processBlock (audio, midi);
        }
        ed.setSize (1440, 740);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (900);   // let the timer move the needles and reels
        snapshot (ed, juce::File (argv[2]));
    }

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

    // Switch two enables off, so the final pictures show a lone pressed key (bypass), a pressed pair (noise, dropout) and raised keys between.
    for (auto* k : keys) if (k->getName() == "dist" || k->getName() == "cassette") k->setToggleState (false, juce::sendNotificationSync);
    CHECK (p->getValueTreeState()->getParameter ("Enable Distortion")->getValue() < 0.5f);

    // A selector writes its choice parameter.
    auto* type = p->getValueTreeState()->getParameter ("Type");
    const auto before = type->getValue();
    strips[0]->mouseDown (juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), { 60.0f, 20.0f }, {}, 0, 0, 0, 0, 0, nullptr, nullptr, juce::Time::getCurrentTime(), { 60.0f, 20.0f }, juce::Time::getCurrentTime(), 1, false));
    CHECK (type->getValue() != before);

    // Full size and half size.
    ed.setSize (1440, 740);
    snapshot (ed, juce::File (argv[1]));
    ed.setSize (720, 370);
    snapshot (ed, juce::File (argv[1]).withFileExtension ("").getSiblingFile (juce::File (argv[1]).getFileNameWithoutExtension() + "_half.png"));

    tmpRoot.deleteRecursively();
    std::cout << (failures ? "FAIL" : "PASS") << "\n";
    return failures;
}
