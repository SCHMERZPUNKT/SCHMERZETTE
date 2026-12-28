// The plugin editor: a tape deck. Everything is laid out on a fixed 1440 x 676 canvas ("design pixels") that is scaled to the window,
// so the whole editor resizes with its aspect ratio kept. One control per host parameter (26) plus the preset bar.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "processor/SchmerzAudioProcessor.h"
#include "presets/PresetStore.h"
#include "PresetBar.h"
#include "Widgets.h"

namespace schmerz::gui
{
class SchmerzEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SchmerzEditor (SchmerzAudioProcessor& p, presets::PresetStore presetStore = presets::PresetStore())
        : juce::AudioProcessorEditor (p), proc (p), store (std::move (presetStore)),
          apvts (*p.getValueTreeState()),
          background (skin), bayLabel (skin), reelLeft (skin.reelLeft), reelRight (skin.reelRight),
          vuLeft (skin, "left"), vuRight (skin, "right"), bar (skin, p, apvts, store)
    {
        addAndMakeVisible (panel);
        panel.setBounds (0, 0, layout::width, layout::height);
        auto add = [this] (juce::Component& c, juce::Rectangle<int> b) { panel.addAndMakeVisible (c); c.setBounds (b); };

        add (background, { 0, 0, layout::width, layout::height });
        add (bayLabel, { 106, 244, 290, 20 });
        add (reelLeft, { 142, 167, 76, 76 });
        add (reelRight, { 291, 165, 76, 76 });
        add (vuLeft, { 680, 96, 188, 188 });
        add (vuRight, { 888, 96, 188, 188 });

        // Keys: the six main keys in the large recess, the two mode keys, and previous / next.
        for (int i = 0; i < 6; ++i)
            addToggleKey (layout::mainKeys[i], { 47 + juce::roundToInt ((float) i * 69.5f), 399, juce::roundToInt (66.5f), 66 });
        for (int k = 0; k < 2; ++k)
            addToggleKey (layout::modeKeys[k], { 519 + juce::roundToInt ((float) k * 68.5f), 199, 66, 64 });
        prevKey.setTitle ("Previous preset");
        nextKey.setTitle ("Next preset");
        add (prevKey, { 519, 99, 66, 64 });
        add (nextKey, { 588, 99, 66, 64 });
        prevKey.onClick = [this] { bar.step (-1); };
        nextKey.onClick = [this] { bar.step (+1); };

        for (auto& s : layout::selectors)
            if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (s.paramId)))
            {
                strips.add (new SelectorStrip (skin, *choice, s));
                add (*strips.getLast(), { (int) s.x, (int) layout::selectorY, (int) layout::selectorW, (int) layout::selectorH });
            }
            else jassertfalse;

        for (auto& k : layout::knobs)
            if (auto* param = apvts.getParameter (k.paramId))
            {
                auto* knob = knobs.add (new DialKnob (skin, k.big));
                knob->setTitle (juce::String (k.label).isNotEmpty() ? juce::String (k.label) : juce::String (param->getName (40)));
                knobAttachments.add (new juce::SliderParameterAttachment (*param, *knob));
                knob->setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
                knob->setPopupDisplayEnabled (true, true, this);
                add (*knob, juce::Rectangle<float> (k.cx - k.size * 0.5f, k.cy - k.size * 0.5f, k.size, k.size).toNearestInt());
            }
            else jassertfalse;

        add (bar, { 0, 0, layout::width, layout::barHeight });
        bayLabel.setText (bar.displayName());
        bar.onNameChanged = [this] (const juce::String& n) { bayLabel.setText (n); };

        bypass = apvts.getRawParameterValue ("Bypass");

        constrainer.setFixedAspectRatio ((double) layout::width / (double) layout::height);
        constrainer.setMinimumSize (layout::width / 2, layout::height / 2);
        constrainer.setMaximumSize (layout::width, layout::height);
        setConstrainer (&constrainer);
        setResizable (true, true);
        const int w = juce::jlimit (layout::width / 2, layout::width, (int) apvts.state.getProperty ("uiWidth", layout::width));
        setSize (w, juce::roundToInt ((float) w * (float) layout::height / (float) layout::width));

        lastTick = juce::Time::getMillisecondCounterHiRes();
        startTimerHz (30);
    }

    ~SchmerzEditor() override { stopTimer(); }

    void resized() override
    {
        panel.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) layout::width));
        panel.setBounds (0, 0, layout::width, layout::height);
        apvts.state.setProperty ("uiWidth", getWidth(), nullptr);
    }

    PresetBar& presetBar() { return bar; }

private:
    void addToggleKey (const layout::KeySpec& spec, juce::Rectangle<int> bounds)
    {
        auto* param = apvts.getParameter (spec.paramId);
        if (param == nullptr) { jassertfalse; return; }
        auto* key = keys.add (new KeyButton (spec.label, true));
        key->setTitle (spec.label);
        keyAttachments.add (new juce::ButtonParameterAttachment (*param, *key));
        panel.addAndMakeVisible (*key);
        key->setBounds (bounds);
    }

    void timerCallback() override
    {
        const double t = juce::Time::getMillisecondCounterHiRes();
        const float dt = juce::jlimit (0.0f, 0.1f, (float) ((t - lastTick) / 1000.0));
        lastTick = t;
        const bool bypassed = bypass != nullptr && bypass->load() > 0.5f;
        if (! bypassed)
        {
            phaseLeft = std::fmod (phaseLeft + dt / 3.6f, 1.0f);
            phaseRight = std::fmod (phaseRight + dt / 2.4f, 1.0f);
        }
        reelLeft.setPhase (phaseLeft);
        reelRight.setPhase (phaseRight);

        // 0 VU sits at -18 dBFS RMS; the needles rest against the left pin when bypassed.
        for (int ch = 0; ch < 2; ++ch)
        {
            const float level = proc.getOutputLevel (ch);
            const float vu = 20.0f * std::log10 (juce::jmax (level, 1.0e-5f)) + 18.0f;
            const float target = bypassed ? -45.0f : VuMeter::angleForVu (vu);
            needle[(size_t) ch] += (target - needle[(size_t) ch]) * (bypassed ? 0.12f : 0.45f);
            (ch == 0 ? vuLeft : vuRight).setAngle (needle[(size_t) ch]);
        }
    }

    SchmerzAudioProcessor& proc;
    presets::PresetStore store;
    juce::AudioProcessorValueTreeState& apvts;
    Skin skin;
    juce::ComponentBoundsConstrainer constrainer;

    juce::Component panel;
    Background background;
    BayLabel bayLabel;
    ReelView reelLeft, reelRight;
    VuMeter vuLeft, vuRight;
    KeyButton prevKey { "prev", false }, nextKey { "next", false };
    juce::OwnedArray<KeyButton> keys;
    juce::OwnedArray<SelectorStrip> strips;
    juce::OwnedArray<DialKnob> knobs;
    PresetBar bar;
    // Attachments are declared last so they are destroyed before the controls they drive.
    juce::OwnedArray<juce::ButtonParameterAttachment> keyAttachments;
    juce::OwnedArray<juce::SliderParameterAttachment> knobAttachments;

    std::atomic<float>* bypass = nullptr;
    double lastTick = 0.0;
    float phaseLeft = 0.0f, phaseRight = 0.0f;
    std::array<float, 2> needle { -45.0f, -45.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SchmerzEditor)
};
} // namespace schmerz::gui
