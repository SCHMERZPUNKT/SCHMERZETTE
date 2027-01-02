// The plugin editor: a tape deck. Everything is laid out on a fixed 1440 x 740 canvas ("design pixels") that is scaled to the window,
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
          vuLeft ({ 681.15f, 50.19f }, 16.07f, 6.54f), vuRight ({ 888.35f, 50.19f }, 15.43f, 9.52f), bar (skin, p, apvts, store)
    {
        addAndMakeVisible (panel);
        panel.setBounds (0, 0, layout::width, layout::height);
        auto add = [this] (juce::Component& c, juce::Rectangle<int> b) { panel.addAndMakeVisible (c); c.setBounds (b); };
        const int top = (int) layout::faceTop;

        add (background, { 0, 0, layout::width, layout::height });
        add (bayLabel, { 115, top + 198, 290, 20 });
        add (reelLeft, { 143, top + 120, 84, 84 });
        add (reelRight, { 290, top + 118, 84, 84 });
        panel.addAndMakeVisible (vuLeft);
        panel.addAndMakeVisible (vuRight);

        // Keys: the six main keys, previous / next, the two mode keys. Each row is one picture-swapping strip with a hit button per key.
        juce::String mainNames[6], modeNames[2], stepNames[2] { "Previous preset", "Next preset" };
        for (int i = 0; i < 6; ++i) mainNames[i] = layout::mainKeys[i].label;
        for (int i = 0; i < 2; ++i) modeNames[i] = layout::modeKeys[i].label;
        mainRow = std::make_unique<KeyStrip> (skin, layout::rowMain, true, mainNames);
        stepRow = std::make_unique<KeyStrip> (skin, layout::rowStep, false, stepNames);
        modeRow = std::make_unique<KeyStrip> (skin, layout::rowMode, true, modeNames);
        for (auto* row : { mainRow.get(), stepRow.get(), modeRow.get() }) panel.addAndMakeVisible (*row);
        for (int i = 0; i < 6; ++i) attachKey (mainRow->button (i), layout::mainKeys[i].paramId);
        for (int i = 0; i < 2; ++i) attachKey (modeRow->button (i), layout::modeKeys[i].paramId);
        stepRow->button (0).onClick = [this] { bar.step (-1); };
        stepRow->button (1).onClick = [this] { bar.step (+1); };

        int rowIndex = layout::rowType;
        for (auto& s : layout::selectors)
        {
            if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (s.paramId)))
            {
                strips.add (new SelectorStrip (skin, *choice, s, rowIndex));
                panel.addAndMakeVisible (*strips.getLast());
            }
            else jassertfalse;
            ++rowIndex;
        }

        for (auto& k : layout::knobs)
            if (auto* param = apvts.getParameter (k.paramId))
            {
                auto* knob = knobs.add (new DialKnob (k));
                knob->setTitle (juce::String (k.label).isNotEmpty() ? juce::String (k.label) : juce::String (param->getName (40)));
                knobAttachments.add (new juce::SliderParameterAttachment (*param, *knob));
                knob->setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
                knob->setPopupDisplayEnabled (true, true, this);
                const auto cap = juce::Rectangle<float> (k.cx - k.r, k.cy + layout::faceTop - k.r, 2.0f * k.r, 2.0f * k.r).getSmallestIntegerContainer();
                add (*knob, cap);
                knob->setCentre ({ k.cx - (float) cap.getX(), k.cy + layout::faceTop - (float) cap.getY() });
            }
            else jassertfalse;

        add (bar, { 0, 0, layout::width, layout::barHeight });
        bayLabel.setText (bar.displayName());
        bar.onNameChanged = [this] (const juce::String& n) { bayLabel.setText (n); };

        bypass = apvts.getRawParameterValue ("Bypass");
        for (auto* row : { mainRow.get(), stepRow.get(), modeRow.get() }) row->refresh();
        for (auto* s : strips) s->refresh();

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
    void attachKey (KeyButton& key, const char* paramId)
    {
        if (auto* param = apvts.getParameter (paramId)) keyAttachments.add (new juce::ButtonParameterAttachment (*param, key));
        else jassertfalse;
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
        for (auto* row : { mainRow.get(), stepRow.get(), modeRow.get() }) row->refresh();
        for (auto* s : strips) s->refresh();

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
    std::unique_ptr<KeyStrip> mainRow, stepRow, modeRow;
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
