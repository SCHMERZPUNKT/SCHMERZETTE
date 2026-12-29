// Builds with -DSCHMERZETTE_JUCE_TESTS=ON. Preset storage against the real processor's parameters, in a temporary folder.
#include <juce_audio_processors/juce_audio_processors.h>
#include "presets/PresetStore.h"
#include "processor/SchmerzAudioProcessor.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

static int failures = 0;
#define CHECK(cond) do { if (! (cond)) { std::cout << "FAILED line " << __LINE__ << ": " #cond "\n"; ++failures; } } while (0)

using schmerz::presets::PresetStore;

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    const auto root = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("schmerzette_preset_test");
    root.deleteRecursively();
    PresetStore store (root);

    std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
    auto* ap = static_cast<SchmerzAudioProcessor*> (p.get());
    auto& tree = *ap->getValueTreeState();
    auto set = [&] (const char* id, float raw) { auto* q = tree.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (raw)); };
    auto get = [&] (const char* id) { auto* q = tree.getParameter (id); return q->convertFrom0to1 (q->getValue()); };

    // Init is built in, first in the list, and is every default.
    CHECK (store.names().size() == 1 && store.names()[0] == "Init");
    PresetStore::Values init0;
    CHECK (store.read (*p, "Init", init0));
    CHECK (init0.count ("Bypass") == 0);          // bypass is not part of a preset
    CHECK (init0.size() == 25);
    CHECK (! PresetStore::differs (*p, init0));

    // Names: empty, hidden and "Init" are refused.
    CHECK (PresetStore::cleanName ("  ").isEmpty());
    CHECK (PresetStore::cleanName (".x").isEmpty());
    CHECK (PresetStore::cleanName ("init").isEmpty());
    CHECK (PresetStore::cleanName ("  Warm  ") == "Warm");

    // Save, change, reload.
    set ("Drive", 0.7f);
    set ("Output Gain", -6.0f);
    set ("Type", 3.0f);
    set ("Enable Noise", 0.0f);
    set ("Bypass", 1.0f);
    CHECK (PresetStore::differs (*p, init0));
    CHECK (store.save (*p, "B side"));
    CHECK (store.save (*p, "A side"));
    CHECK (! store.save (*p, "Init"));
    CHECK (store.names().joinIntoString ("|") == "Init|A side|B side");   // Init first, then alphabetical

    set ("Drive", 0.1f);
    set ("Type", 0.0f);
    set ("Bypass", 0.0f);
    CHECK (store.load (*p, "A side"));
    CHECK (std::abs (get ("Drive") - 0.7f) < 1e-4f);
    CHECK (std::abs (get ("Output Gain") + 6.0f) < 1e-3f);
    CHECK (juce::roundToInt (get ("Type")) == 3);
    CHECK (get ("Enable Noise") < 0.5f);
    CHECK (get ("Bypass") < 0.5f);                // loading leaves bypass as it was

    PresetStore::Values base;
    CHECK (store.load (*p, "A side", &base));
    CHECK (! PresetStore::differs (*p, base));
    set ("Bypass", 1.0f);
    CHECK (! PresetStore::differs (*p, base));    // bypass never counts as an edit
    set ("Tone", 0.9f);
    CHECK (PresetStore::differs (*p, base));
    CHECK (store.load (*p, "Init"));
    CHECK (std::abs (get ("Drive")) < 1e-4f && std::abs (get ("Output Gain")) < 1e-3f);

    // A missing or damaged file is not a preset.
    CHECK (! store.load (*p, "nope"));
    store.fileFor ("junk").getParentDirectory().createDirectory();
    store.fileFor ("junk").replaceWithText ("not xml");
    CHECK (! store.load (*p, "junk"));

    // Favourites: stored by name, Init never, a deleted preset drops out.
    CHECK (! store.isFavourite ("A side"));
    store.setFavourite ("A side", true);
    store.setFavourite ("Init", true);
    CHECK (store.isFavourite ("A side"));
    CHECK (store.favouriteNames().joinIntoString ("|") == "A side");
    store.fileFor ("A side").deleteFile();
    CHECK (store.favouriteNames().isEmpty());

    // The loaded name travels with the plugin state.
    tree.state.setProperty ("presetName", "B side", nullptr);
    juce::MemoryBlock block;
    p->getStateInformation (block);
    std::unique_ptr<juce::AudioProcessor> q (createPluginFilter());
    q->setStateInformation (block.getData(), (int) block.getSize());
    CHECK (static_cast<SchmerzAudioProcessor*> (q.get())->getValueTreeState()->state.getProperty ("presetName").toString() == "B side");

    root.deleteRecursively();
    std::cout << (failures ? "FAIL" : "PASS") << "\n";
    return failures;
}
