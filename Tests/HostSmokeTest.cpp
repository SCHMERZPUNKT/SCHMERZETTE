// Builds with -DSCHMERZETTE_JUCE_TESTS=ON. Loads the built VST3 the way a host does and checks what a host sees: the version, the parameter list,
// the bypass parameter, audio processing, and that bypass passes the input through untouched. Usage: HostSmokeTest <path to SCHMERZETTE.vst3>
#include <juce_audio_processors/juce_audio_processors.h>

static int failures = 0;
#define CHECK(cond) do { if (! (cond)) { std::cout << "FAILED line " << __LINE__ << ": " #cond "\n"; ++failures; } } while (0)

int main (int, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    juce::AudioPluginFormatManager formats;
    formats.addFormat (new juce::VST3PluginFormat());

    juce::OwnedArray<juce::PluginDescription> found;
    juce::KnownPluginList list;
    list.scanAndAddFile (argv[1], false, found, *formats.getFormat (0));
    CHECK (found.size() == 1);
    if (found.isEmpty()) return 1;

    juce::String error;
    auto plugin = formats.createPluginInstance (*found[0], 48000.0, 512, error);
    CHECK (plugin != nullptr);
    if (plugin == nullptr) { std::cout << error << "\n"; return 1; }

    std::cout << "name=" << plugin->getName() << " params=" << plugin->getParameters().size() << "\n";
    CHECK (plugin->getName() == "SCHMERZETTE");
    std::cout << "version=" << found[0]->version << "\n";
    CHECK (found[0]->version == SCHMERZETTE_VERSION);   // the bundle carries the version set in CMakeLists.txt
    CHECK (plugin->getParameters().size() == 26);
    auto* bypass = plugin->getBypassParameter();
    CHECK (bypass != nullptr);
    CHECK (plugin->getTotalNumInputChannels() == 2 && plugin->getTotalNumOutputChannels() == 2);

    plugin->prepareToPlay (48000.0, 512);
    juce::AudioBuffer<float> in (2, 512), buf (2, 512);
    for (int i = 0; i < 512; ++i)
        for (int ch = 0; ch < 2; ++ch) in.setSample (ch, i, 0.4f * std::sin (0.05f * (float) i));

    // Defaults: processes without blowing up.
    juce::MidiBuffer midi;
    for (int b = 0; b < 8; ++b) { buf.makeCopyOf (in); plugin->processBlock (buf, midi); }
    float peak = 0.0f;
    for (int ch = 0; ch < 2; ++ch) peak = juce::jmax (peak, buf.getMagnitude (ch, 0, 512));
    CHECK (std::isfinite (peak) && peak > 0.0f);

    // Bypass: the host's bypass parameter makes the plugin pass the input through exactly.
    if (bypass != nullptr)
    {
        bypass->setValue (1.0f);
        for (int b = 0; b < 2; ++b) { buf.makeCopyOf (in); plugin->processBlock (buf, midi); }   // the parameter change reaches the plugin on the next block
        float diff = 0.0f;
        for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < 512; ++i) diff = juce::jmax (diff, std::abs (buf.getSample (ch, i) - in.getSample (ch, i)));
        std::cout << "bypass value=" << bypass->getValue() << " name=" << bypass->getName (20) << " diff=" << diff << "\n";
        CHECK (diff == 0.0f);
    }

    // State round trip through the plugin interface.
    juce::MemoryBlock block;
    plugin->getStateInformation (block);
    CHECK (block.getSize() > 4);
    plugin->setStateInformation (block.getData(), (int) block.getSize());

    plugin->releaseResources();
    std::cout << (failures ? "FAIL" : "PASS") << "\n";
    return failures;
}
