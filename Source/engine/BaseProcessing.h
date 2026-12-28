// engine::BaseProcessing: root of the processing tree (effects, chains, managers).
//
// Each node holds its parameter tree service, its application properties service, its element id,
// a set of value-to-text formatters, and the panic, created and listener-linked flags.
// The five formatters are built by the static helpers below (each is (float value, int maxLen) -> juce::String).
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <cstdint>
#include <functional>
#include <memory>

namespace engine
{
namespace services
{
    class ParametersTreeStateService;
    class AppPropertiesService;
}

// Per-block information passed down the processing tree.
struct ProcessorInfo
{
    double       sampleRate  = 0.0;   // must be set by the caller; 0 makes Dsp::process push sr = 0 into filters
    std::uint64_t playheadWord = 0;   // TODO: not populated yet; nothing in engine core reads it
    unsigned int numChannels = 0;
    int          numSamples  = 0;
};

class BaseProcessing
{
public:
    using ValueToString = std::function<juce::String (float, int)>;

    BaseProcessing() = default;
    virtual ~BaseProcessing();

    // Subclasses implement the audio processing.
    virtual void process (juce::AudioBuffer<float>& buffer, const ProcessorInfo& info) = 0;

    // Registers this node with the tree. Runs once (guarded by `created`), then calls onCreate().
    void create (juce::AudioProcessor& processor,
                 const std::shared_ptr<services::ParametersTreeStateService>& treeState,
                 const std::shared_ptr<services::AppPropertiesService>& appProperties,
                 int elementId);

protected:
    // Called at the end of create(). Subclasses register their parameters here.
    virtual void onCreate (juce::AudioProcessor& processor);

public:
    virtual void startPanic();
    // 1 for leaf effects, 0 for chains (see effects::Base and managers::EffectsChain).
    virtual int getProcessType() const = 0;
    virtual void panic();
    virtual void prepare();
    virtual unsigned int prepareToPlay (double sampleRate, unsigned int blockSize);
    // TODO: the parameter type is not final; EffectsChain::linkListeners forwards the shared_ptr it receives.
    virtual void linkListeners (const std::shared_ptr<services::AppPropertiesService>& props);
    virtual void unlinkListeners();

    // Value-to-text formatters. Bodies are not implemented yet.
    static ValueToString twoDecimalStringFromValue();   // TODO: body
    static ValueToString oneDecimalStringFromValue();   // TODO: body
    static ValueToString timeLabel();                   // TODO: body
    static ValueToString percentStringFromValue();      // TODO: body
    static ValueToString intStringFromValue();          // TODO: body

    bool isPanicking() const noexcept { return panicking; }

    // Data members are public because the managers (EffectsChain etc.) read and write the
    // flags and the tree state of their children directly.
    std::shared_ptr<services::ParametersTreeStateService> treeState;
    std::shared_ptr<services::AppPropertiesService>       appProperties;
    int                                                   elementId = 0;
    ValueToString                                         formatters[5];

    bool listenersLinked = false;  // set by EffectsChain::linkListeners, cleared by unlinkListeners
    bool panicking = false;        // set by startPanic
    bool created   = false;        // set by create; create is a no-op once set
};

} // namespace engine
