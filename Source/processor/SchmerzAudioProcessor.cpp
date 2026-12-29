// SchmerzAudioProcessor implementation. See SchmerzAudioProcessor.h.
#include "gui/SchmerzEditor.h"
#include "SchmerzAudioProcessor.h"
#include "managers/SignalChain.h"
#include "engine/BaseProcessing.h"
#include "engine/services/AppPropertiesService.h"
#include "engine/services/ParametersTreeStateService.h"
#include "engine/services/StateBlock.h"

SchmerzAudioProcessor::SchmerzAudioProcessor()
    : juce::AudioProcessor (BusesProperties()
                                .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    // Log header, written through juce::Logger (stderr when no logger is set).
    juce::Logger::writeToLog ("System: " + juce::SystemStats::getOperatingSystemName());
    juce::Logger::writeToLog ("DAW: " + juce::String (juce::PluginHostType().getHostDescription()));

    treeState     = std::make_shared<engine::services::ParametersTreeStateService>();
    appProperties = std::make_shared<engine::services::AppPropertiesService>();   // TODO: folders and options are not set yet

    // The chain creates the toggles and elements, and their parameters go into treeState (via BaseProcessing::create).
    chain = std::make_shared<managers::SignalChain>();
    chain->create (*this, treeState, appProperties, 0);

    // Bypass is registered last so it follows the chain's parameters in the host's list.
    bypassParam = new juce::AudioParameterBool (juce::ParameterID (schmerz::ids::bypass), "Bypass", false);
    treeState->addProcessorParameter (bypassParam, nullptr);

    // Every parameter is registered now, so the value tree can be built from them.
    treeState->initialise (*this);
}

SchmerzAudioProcessor::~SchmerzAudioProcessor()
{
    juce::Logger::setCurrentLogger (nullptr);
    chain.reset();
}

// Each element's processor gets (sampleRate, samplesPerBlock). See engine::managers::EffectsChain::prepareToPlay.
void SchmerzAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    chain->prepareToPlay (sampleRate, (unsigned int) samplesPerBlock);
    dryBuffer.setSize (2, juce::jmax (1, samplesPerBlock));
}

void SchmerzAudioProcessor::releaseResources() {}

void SchmerzAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    // Flush denormals to zero.
    juce::ScopedNoDenormals noDenormals;

    // Clear output channels that have no input counterpart.
    const int numSamples = buffer.getNumSamples();
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    // Per-block info. The sample rate comes from the host.
    // TODO: the playhead word is not populated yet. channelData is not part of engine::ProcessorInfo.
    engine::ProcessorInfo info;
    info.sampleRate  = getSampleRate();
    info.numChannels = (unsigned int) getTotalNumInputChannels();
    info.numSamples  = numSamples;

    // Bypass is this processor's own parameter (see getBypassParameter), so the host never calls processBlockBypassed:
    // it is honoured here. The wet signal is faded in and out over 10 ms; once fully bypassed the chain is skipped.
    const float wetTarget = (bypassParam != nullptr && bypassParam->get()) ? 0.0f : 1.0f;
    const bool fading = wetGain != wetTarget;
    if (! fading && wetTarget == 0.0f)
    {
        updateLevels (buffer, numSamples);
        return;
    }

    const int dryChannels = juce::jmin (2, buffer.getNumChannels());
    if (fading)
    {
        dryBuffer.setSize (2, numSamples, false, false, true);   // reallocates only if a host sends a block bigger than it announced
        for (int ch = 0; ch < dryChannels; ++ch) dryBuffer.copyFrom (ch, 0, buffer, ch, 0, numSamples);
    }

    // Pass 1: each element runs panic() if it is panicking, then prepare().
    chain->prepare();

    // Pass 2: each element runs unless its enable toggle is off. engine::managers::EffectsChain::process
    // implements that gate, so the six toggles bypass their elements.
    chain->process (buffer, info);

    if (fading)
    {
        const float step = 1.0f / (0.010f * (float) juce::jmax (1.0, getSampleRate()));
        for (int i = 0; i < numSamples; ++i)
        {
            wetGain = wetTarget > wetGain ? juce::jmin (wetTarget, wetGain + step) : juce::jmax (wetTarget, wetGain - step);
            for (int ch = 0; ch < dryChannels; ++ch)
            {
                const float dry = dryBuffer.getSample (ch, i);
                buffer.setSample (ch, i, dry + (buffer.getSample (ch, i) - dry) * wetGain);
            }
        }
    }

    updateLevels (buffer, numSamples);
}

// VU level: block RMS per channel, smoothed with a ~65 ms time constant (the VU rise time to 99% is 300 ms).
void SchmerzAudioProcessor::updateLevels (const juce::AudioBuffer<float>& buffer, int numSamples)
{
    const float coeff = 1.0f - std::exp (-(float) numSamples / (0.065f * (float) juce::jmax (1.0, getSampleRate())));
    for (int ch = 0; ch < 2; ++ch)
    {
        float rms = 0.0f;
        if (ch < buffer.getNumChannels() && numSamples > 0)
        {
            const float* d = buffer.getReadPointer (ch);
            float sum = 0.0f;
            for (int i = 0; i < numSamples; ++i) sum += d[i] * d[i];
            rms = std::sqrt (sum / (float) numSamples);
        }
        auto& s = levelState[(size_t) ch];
        s += (rms - s) * coeff;
        outputLevel[(size_t) ch].store (s, std::memory_order_relaxed);
    }
}

juce::AudioProcessorValueTreeState* SchmerzAudioProcessor::getValueTreeState() const
{
    return (chain != nullptr && chain->treeState != nullptr) ? chain->treeState->valueTreeState.get() : nullptr;
}

void SchmerzAudioProcessor::processBlock (juce::AudioBuffer<double>&, juce::MidiBuffer&) {}

const juce::String SchmerzAudioProcessor::getName() const { return "SCHMERZETTE"; }

double SchmerzAudioProcessor::getTailLengthSeconds() const { return 0.0; }

bool SchmerzAudioProcessor::acceptsMidi() const { return false; }
bool SchmerzAudioProcessor::producesMidi() const { return false; }
bool SchmerzAudioProcessor::isMidiEffect() const { return false; }

bool SchmerzAudioProcessor::hasEditor() const { return true; }

int SchmerzAudioProcessor::getNumPrograms() { return 1; }
int SchmerzAudioProcessor::getCurrentProgram() { return 0; }
void SchmerzAudioProcessor::setCurrentProgram (int) {}

const juce::String SchmerzAudioProcessor::getProgramName (int) { return "SCHMERZETTE"; }

void SchmerzAudioProcessor::changeProgramName (int, const juce::String&) {}

void SchmerzAudioProcessor::parameterChanged (const juce::String&, float) {}

void SchmerzAudioProcessor::saveCurrentStateMode (const std::string& mode)
{
    stateMode = juce::String (mode);
}

// Uses JUCE's default bus layout check.
// TODO: a stricter check of the main input and output channel sets is not implemented yet.
bool SchmerzAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return juce::AudioProcessor::isBusesLayoutSupported (layouts);
}

juce::AudioProcessorEditor* SchmerzAudioProcessor::createEditor()
{
    return new schmerz::gui::SchmerzEditor (*this);
}

// Frames the XML of the tree state as a VC2! block (see StateBlock.h).
void SchmerzAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (chain == nullptr || chain->treeState == nullptr || chain->treeState->valueTreeState == nullptr)
        return;

    const auto xml = chain->treeState->copyState().createXml();
    if (xml == nullptr)
        return;

    destData = engine::services::state::encode (xml->toString (juce::XmlElement::TextFormat()));
}

// Restores the tree state from a VC2! block. The tag-name repair hooks of ParametersTreeStateService are not used.
void SchmerzAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (chain == nullptr || chain->treeState == nullptr || chain->treeState->valueTreeState == nullptr)
        return;

    const auto text = engine::services::state::decode (data, sizeInBytes);
    if (text.isEmpty())
        return;

    auto xml = juce::XmlDocument::parse (text);
    if (xml == nullptr)
        return;

    // Apply only when the root tag matches the state's type, compared ignoring case.
    // The state type is "SchmerzState".
    const auto stateType = chain->treeState->valueTreeState->state.getType().toString();
    if (xml->getTagName().equalsIgnoreCase (stateType))
        chain->treeState->updateValueTreeState (juce::ValueTree::fromXml (*xml));
}

juce::ValueTree SchmerzAudioProcessor::copyState() const
{
    return (chain != nullptr && chain->treeState != nullptr) ? chain->treeState->copyState() : juce::ValueTree();
}

void SchmerzAudioProcessor::applyState (const juce::ValueTree& tree)
{
    if (chain != nullptr && chain->treeState != nullptr && chain->treeState->valueTreeState != nullptr)
        chain->treeState->updateValueTreeState (tree);
}

// JUCE plugin entry point, the host-facing factory.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SchmerzAudioProcessor(); }
