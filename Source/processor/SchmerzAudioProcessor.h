// SchmerzAudioProcessor: the JUCE audio processor for the plugin. Owns the signal chain and the
// parameter tree, and handles state save/restore.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include <array>
#include <atomic>
#include <memory>
#include <string>

namespace managers { class SignalChain; }
namespace engine::services { class ParametersTreeStateService; class AppPropertiesService; }

class SchmerzAudioProcessor : public juce::AudioProcessor
{
public:
    SchmerzAudioProcessor();
    ~SchmerzAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;
    void processBlock (juce::AudioBuffer<double>&, juce::MidiBuffer&) override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    // The Bypass parameter is the host's bypass: the host's bypass button and the editor's Bypass key are the same control.
    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParam; }

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Not overrides. Called by the GUI and state code.
    void parameterChanged (const juce::String& parameterId, float newValue);
    void saveCurrentStateMode (const std::string& mode);

    // Used by the editor's preset bar.
    juce::ValueTree copyState() const;
    void applyState (const juce::ValueTree& tree);

    // The parameter tree. Its state also carries small editor settings (preset name, window width). Null before the chain exists.
    juce::AudioProcessorValueTreeState* getValueTreeState() const;

    // Output level for the VU meters: the block RMS of each output channel, smoothed with a VU-style time constant (linear amplitude).
    float getOutputLevel (int channel) const { return outputLevel[(size_t) juce::jlimit (0, 1, channel)].load(); }

private:
    juce::AudioParameterBool* bypassParam = nullptr;   // owned by the parameter tree
    void updateLevels (const juce::AudioBuffer<float>& buffer, int numSamples);

    float wetGain = 1.0f;                // 1 = fully processed, 0 = bypassed; audio thread only
    juce::AudioBuffer<float> dryBuffer;  // the input, kept while crossfading
    std::array<std::atomic<float>, 2> outputLevel {};
    std::array<float, 2> levelState {};
    // The signal chain. Shared because the editor takes a reference to it.
    std::shared_ptr<managers::SignalChain> chain;

    // Passed to every chain element by BaseProcessing::create. Built in the constructor, before the chain.
    std::shared_ptr<engine::services::ParametersTreeStateService> treeState;
    std::shared_ptr<engine::services::AppPropertiesService>       appProperties;

    // The current state mode, "cassette_1" by default.
    juce::String stateMode { "cassette_1" };

    // TODO: the logger and the mutexes that guard it are not set up yet, and the services' folders and
    // options are not configured.

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SchmerzAudioProcessor)
};
