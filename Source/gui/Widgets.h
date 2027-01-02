// The editor's controls and display parts. All sizes are in design pixels; the whole editor is scaled by a transform. The deck itself is a
// rendered picture (Skin::scene), so the controls draw only what moves: knob pointers, pressed keys, reels, needles and a few printed words.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Skin.h"

namespace schmerz::gui
{
// A rotary control. The knob body is part of the render, so only the pointer is drawn: a dark bar from radius a to radius b of the cap.
// `centre` is where the cap's centre is in this component's own coordinates (the component's bounds are whole pixels, the cap is not).
class DialKnob final : public juce::Slider
{
public:
    explicit DialKnob (const layout::KnobSpec& spec) : radius (spec.r), big (layout::isBig (spec))
    {
        setSliderStyle (juce::Slider::RotaryVerticalDrag);
        setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        setMouseDragSensitivity (220);
        setScrollWheelEnabled (true);
        setWantsKeyboardFocus (false);
    }

    void setCentre (juce::Point<float> c) { centre = c; }

    void paint (juce::Graphics& g) override
    {
        const float a = big ? 0.66f : 0.40f, b = 0.93f, w = big ? 4.6f : 2.7f;
        const float prop = (float) valueToProportionOfLength (getValue());
        const auto rot = juce::AffineTransform::rotation (juce::degreesToRadians (-135.0f + prop * 270.0f), centre.x, centre.y);
        const juce::Rectangle<float> bar (centre.x - w * 0.5f, centre.y - b * radius, w, (b - a) * radius);
        juce::Path p;
        p.addRoundedRectangle (bar, 2.0f);
        juce::FillType fill (juce::ColourGradient (juce::Colour (0xff050506), bar.getX(), 0.0f, juce::Colour (0xff26272a), bar.getRight(), 0.0f, false));
        fill.transform = rot;   // the shading turns with the pointer
        g.setFillType (fill);
        g.fillPath (p, rot);
        g.setColour (juce::Colours::white.withAlpha (0.28f));
        g.strokePath (p, juce::PathStrokeType (0.5f), rot);
    }

private:
    float radius;
    bool big;
    juce::Point<float> centre;
};

// A key's hit area. It draws nothing itself: the row it belongs to draws the pressed look. A toggle is "on" while its state is on, a
// momentary key (previous / next) while the mouse holds it down.
class KeyButton final : public juce::Button
{
public:
    KeyButton (const juce::String& name, bool latching) : juce::Button (name), latches (latching)
    {
        setClickingTogglesState (latching);
        setWantsKeyboardFocus (false);
    }

    bool isPressedLook() const { return latches ? getToggleState() : isDown(); }

    std::function<void()> onChange;

    void paintButton (juce::Graphics&, bool, bool) override {}
    void buttonStateChanged() override { if (onChange) onChange(); }

private:
    bool latches;
};

// A row of keys drawn from the render. A pressed key swaps in the matching piece of a second render in which the key is down: each half
// of it comes from the render that agrees with the neighbour on that side (down: that one is pressed too, up: it is raised).
class KeyRowBase : public juce::Component
{
public:
    KeyRowBase (const Skin& s, int rowIndex, juce::Rectangle<float> extra = {}) : skin (s), row (rowIndex), count (layout::keyCounts[rowIndex])
    {
        auto area = rectOf (0);
        for (int i = 1; i < count; ++i) area = area.getUnion (rectOf (i));
        if (! extra.isEmpty()) area = area.getUnion (extra);
        const auto outer = area.getSmallestIntegerContainer();
        origin = outer.getPosition().toFloat();
        setBounds (outer.translated (0, (int) layout::faceTop));
    }

    // Repaint if the pressed pattern changed.
    void refresh()
    {
        unsigned mask = 0;
        for (int i = 0; i < count; ++i) if (isOn (i)) mask |= 1u << i;
        if (mask != lastMask) { lastMask = mask; repaint(); }
    }

    void paint (juce::Graphics& g) override
    {
        g.addTransform (juce::AffineTransform::translation (-origin.x, -origin.y));
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        for (int i = 0; i < count; ++i)
            if (isOn (i))
            {
                const bool leftDown = i == 0 || isOn (i - 1), rightDown = i == count - 1 || isOn (i + 1);
                const auto r = rectOf (i);
                g.drawImage (sprite (i, leftDown, rightDown), r);
            }
        paintExtra (g);
    }

protected:
    virtual bool isOn (int key) const = 0;
    virtual void paintExtra (juce::Graphics&) {}   // drawn in scene coordinates

    juce::Rectangle<float> rectOf (int i) const { const auto& k = layout::keyRects[row][i]; return { k.x, k.y, k.w, k.h }; }
    juce::Rectangle<int> localRect (int i) const { return rectOf (i).translated (-origin.x, -origin.y).getSmallestIntegerContainer(); }

    const Skin& skin;
    const int row, count;
    juce::Point<float> origin;

private:
    // The pressed key as a picture of its own, cut from the two renders at their full resolution (2 px per design pixel, and every key's
    // edges fall on whole pixels), so the two halves meet exactly. Built when first needed, 4 variants per key at most.
    const juce::Image& sprite (int i, bool leftDown, bool rightDown)
    {
        auto& img = sprites[(size_t) i][(leftDown ? 1u : 0u) | (rightDown ? 2u : 0u)];
        if (! img.isValid())
        {
            const auto r = rectOf (i);
            const int x = juce::roundToInt (r.getX() * 2.0f), y = juce::roundToInt (r.getY() * 2.0f), w = juce::roundToInt (r.getWidth() * 2.0f), h = juce::roundToInt (r.getHeight() * 2.0f);
            const int wl = w / 2;
            img = juce::Image (juce::Image::ARGB, w, h, true);
            juce::Graphics gi (img);
            gi.drawImage (leftDown ? skin.keysDown : skin.keysUp, 0, 0, wl, h, x, y, wl, h);
            gi.drawImage (rightDown ? skin.keysDown : skin.keysUp, wl, 0, w - wl, h, x + wl, y, w - wl, h);
        }
        return img;
    }

    unsigned lastMask = 0;
    std::array<std::array<juce::Image, 4>, 6> sprites;
};

// One of the toggle rows (or previous / next): a hit button per key, attached to parameters by the editor.
class KeyStrip final : public KeyRowBase
{
public:
    KeyStrip (const Skin& s, int rowIndex, bool latching, const juce::String* names) : KeyRowBase (s, rowIndex)
    {
        for (int i = 0; i < count; ++i)
        {
            auto* b = buttons.add (new KeyButton (names[i], latching));
            b->setTitle (names[i]);
            b->onChange = [this] { refresh(); };
            addAndMakeVisible (b);
            b->setBounds (localRect (i));
        }
    }

    KeyButton& button (int i) { return *buttons[i]; }
    bool isOn (int key) const override { return buttons[key]->isPressedLook(); }

private:
    juce::OwnedArray<KeyButton> buttons;
};

// A row of keys that selects one value of a choice parameter, with the chosen key's name underneath.
class SelectorStrip final : public KeyRowBase
{
public:
    SelectorStrip (const Skin& s, juce::AudioParameterChoice& choiceParam, const layout::SelectorSpec& spec, int rowIndex)
        : KeyRowBase (s, rowIndex, { spec.x, layout::selectorNameY, layout::selectorW, 15.0f }), nameX (spec.x),
          attachment (choiceParam, [this] (float v) { index = juce::roundToInt (v); refresh(); repaint(); })
    {
        for (int i = 0; i < count; ++i) names.add (spec.names[i]);
        attachment.sendInitialUpdate();
        setTitle (spec.title);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        for (int i = 0; i < count; ++i)
            if (localRect (i).toFloat().expanded (1.0f, 3.0f).contains (e.position)) { attachment.setValueAsCompleteGesture ((float) i); return; }
    }

    bool isOn (int key) const override { return key == index; }

protected:
    void paintExtra (juce::Graphics& g) override
    {
        g.setColour (col::ink);
        g.setFont (skin.label (12.0f));
        g.drawText (names[juce::jlimit (0, count - 1, index)], juce::Rectangle<float> (nameX, layout::selectorNameY, layout::selectorW, 15.0f), juce::Justification::centred, false);
    }

private:
    float nameX;
    int index = 0;
    juce::StringArray names;
    juce::ParameterAttachment attachment;
};

// One of the cassette's two reels: a frame of a 12 x 12 sheet (144 frames, 2.5 degrees apart), shown through a round window.
class ReelView final : public juce::Component
{
public:
    explicit ReelView (const juce::Image& sheet) : image (sheet) { setInterceptsMouseClicks (false, false); }

    void setPhase (float p)
    {
        const int f = juce::jlimit (0, 143, (int) (p * 144.0f));
        if (f != frame) { frame = f; repaint(); }
    }

    void paint (juce::Graphics& g) override
    {
        const int cell = image.getWidth() / 12;
        juce::Path window;
        window.addEllipse (1.0f, 1.0f, 82.0f, 82.0f);   // circle of radius 41 round the centre
        g.reduceClipRegion (window, {});
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (image, 0, 0, getWidth(), getHeight(), (frame % 12) * cell, (frame / 12) * cell, cell, cell);
    }

private:
    juce::Image image;
    int frame = -1;
};

// The preset name printed on the cassette label.
class BayLabel final : public juce::Component
{
public:
    explicit BayLabel (const Skin& s) : skin (s) { setInterceptsMouseClicks (false, false); }
    void setText (const juce::String& t) { if (t != text) { text = t; repaint(); } }
    void paint (juce::Graphics& g) override
    {
        g.setColour (col::ink);
        g.setFont (skin.label (13.0f));
        g.drawText (text, getLocalBounds().toFloat(), juce::Justification::centredLeft, true);
    }

private:
    const Skin& skin;
    juce::String text;
};

// A VU meter: a needle (with a soft shadow) and the reflection on the glass, over the housing in the render. Needle angles are degrees
// from straight up; the scale runs from about -38 (-20 VU) to +45 (+3 VU). Drawn on the design's 186 x 186 grid.
class VuMeter final : public juce::Component
{
public:
    // `at`: the meter's top left in scene coordinates; `clipX`: left edge of the window the needle moves in; `glassX`: left edge of the glass.
    VuMeter (juce::Point<float> at, float clipX, float glassX) : offset (at.x - std::floor (at.x), at.y - std::floor (at.y)), clipLeft (clipX), glassLeft (glassX)
    {
        setInterceptsMouseClicks (false, false);
        setBounds ((int) std::floor (at.x), (int) std::floor (at.y) + (int) layout::faceTop, 188, 188);
    }

    void setAngle (float deg) { if (std::abs (deg - angle) > 0.05f) { angle = deg; repaint(); } }

    // Needle angle for a level in VU (0 VU is at +19 degrees); below the scale the needle rests against the left pin.
    static float angleForVu (float vu)
    {
        static const float table[][2] = { { -26, -45 }, { -20, -38.4f }, { -10, -25.0f }, { -7, -16.9f }, { -5, -9.4f }, { -3, 0.0f },
                                          { -2, 5.7f }, { -1, 12.2f }, { 0, 18.9f }, { 1, 26.3f }, { 2, 35.8f }, { 3, 45.0f } };
        constexpr int n = (int) (sizeof (table) / sizeof (table[0]));
        if (vu <= table[0][0]) return table[0][1];
        for (int i = 1; i < n; ++i)
            if (vu <= table[i][0])
            {
                const float t = (vu - table[i - 1][0]) / (table[i][0] - table[i - 1][0]);
                return table[i - 1][1] + t * (table[i][1] - table[i - 1][1]);
            }
        return table[n - 1][1];
    }

    void paint (juce::Graphics& g) override
    {
        g.addTransform (juce::AffineTransform::scale (185.29f / 186.0f).translated (offset.x, offset.y));
        const juce::Point<float> pivot (93.0f, 126.0f);
        const auto rot = juce::AffineTransform::rotation (juce::degreesToRadians (angle), pivot.x, pivot.y);
        juce::Path needle, shadowNeedle;
        needle.startNewSubPath (pivot);
        needle.lineTo (93.0f, 39.0f);
        shadowNeedle.startNewSubPath (pivot);
        shadowNeedle.lineTo (93.0f, 40.0f);
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (juce::Rectangle<float> (clipLeft, 20.49f, 153.53f, 95.81f).getSmallestIntegerContainer());
            const auto shift = juce::AffineTransform::translation (2.6f, 3.4f);
            g.setColour (juce::Colour (0xff2a1600).withAlpha (0.14f));   // a soft shadow: three strokes of falling strength
            g.strokePath (shadowNeedle, juce::PathStrokeType (3.4f), rot.followedBy (shift));
            g.setColour (juce::Colour (0xff2a1600).withAlpha (0.18f));
            g.strokePath (shadowNeedle, juce::PathStrokeType (2.4f), rot.followedBy (shift));
            g.setColour (juce::Colour (0xff2a1600).withAlpha (0.16f));
            g.strokePath (shadowNeedle, juce::PathStrokeType (1.6f), rot.followedBy (shift));
            g.setColour (juce::Colour (0xff120d09));
            g.strokePath (needle, juce::PathStrokeType (1.15f), rot);
        }
        // the glass: stripes of white across the meter, in the box's own skewed gradient space
        juce::ColourGradient glass (juce::Colours::white.withAlpha (0.20f), 0.0f, 0.0f, juce::Colours::transparentWhite, 1.0f, 0.9f, false);
        glass.addColour (0.30, juce::Colours::white.withAlpha (0.07f));
        glass.addColour (0.305, juce::Colours::transparentWhite);
        glass.addColour (0.62, juce::Colours::transparentWhite);
        glass.addColour (0.625, juce::Colours::white.withAlpha (0.05f));
        glass.addColour (0.74, juce::Colours::white.withAlpha (0.02f));
        glass.addColour (0.745, juce::Colours::transparentWhite);
        const juce::Rectangle<float> box (glassLeft, -2.78f, 174.46f, 119.69f);
        juce::FillType fill (glass);
        fill.transform = juce::AffineTransform::scale (box.getWidth(), box.getHeight()).translated (box.getX(), box.getY());
        g.setFillType (fill);
        g.fillRect (box);
    }

private:
    juce::Point<float> offset;
    float clipLeft, glassLeft;
    float angle = -45.0f;
};

// Everything that never changes: the rendered deck and the words printed on it (headers, key and knob names, scale, model line).
class Background final : public juce::Component
{
public:
    explicit Background (const Skin& s) : skin (s) { setInterceptsMouseClicks (false, false); setOpaque (true); setBufferedToImage (true); }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::panel);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (skin.scene, juce::Rectangle<float> (0.0f, layout::faceTop, (float) layout::width, (float) layout::height - layout::faceTop));

        g.addTransform (juce::AffineTransform::translation (0.0f, layout::faceTop));   // from here on: scene coordinates
        g.setColour (col::ink);
        for (auto& h : layout::headers) drawHeader (g, h.x, h.y, h.w, h.text);
        drawKeyLabels (g);
        drawKnobLabels (g);
        drawMixScale (g);

        g.setColour (col::ink);
        g.setFont (skin.label (12.0f));
        g.drawText ("left", juce::Rectangle<float> (734.59f, 207.84f, 80.0f, 15.0f), juce::Justification::centred, false);
        g.drawText ("right", juce::Rectangle<float> (944.85f, 207.84f, 80.0f, 15.0f), juce::Justification::centred, false);
        g.setFont (skin.label (13.0f));
        g.drawText ("stereo cassette tape deck", juce::Rectangle<float> (1200.0f, 86.0f, 240.0f, 15.0f), juce::Justification::centredLeft, false);
        g.drawText ("model se-1", juce::Rectangle<float> (1200.0f, 104.0f, 240.0f, 15.0f), juce::Justification::centredLeft, false);
    }

private:
    void drawHeader (juce::Graphics& g, float x, float y, float w, const juce::String& text) const
    {
        const auto font = skin.label (13.0f);
        const float tw = font.getStringWidthFloat (text);
        const float lineW = (w - tw) * 0.5f - 8.0f, cy = y + 7.5f;
        for (int pass = 0; pass < 2; ++pass)
        {
            g.setColour (pass == 0 ? juce::Colours::white.withAlpha (0.45f) : juce::Colour (0xff55565a));
            const float yy = cy - 0.5f + (pass == 0 ? 1.0f : 0.0f);
            g.fillRect (x, yy, lineW, 1.0f);
            g.fillRect (x + w - lineW, yy, lineW, 1.0f);
        }
        g.setColour (col::ink);
        g.setFont (font);
        g.drawText (text, juce::Rectangle<float> (x, y, w, 15.0f), juce::Justification::centred, false);
    }

    // The word under each key; previous / next carry a seek arrow on the side they point to.
    void drawKeyLabels (juce::Graphics& g) const
    {
        const auto font = skin.label (12.0f);
        for (int row = 0; row < layout::rowCount; ++row)
            for (int i = 0; i < layout::keyCounts[row]; ++i)
            {
                const auto& k = layout::keyRects[row][i];
                juce::String text;
                switch (row)
                {
                    case layout::rowMain: text = layout::mainKeys[i].label; break;
                    case layout::rowStep: text = i == 0 ? "prev" : "next"; break;
                    case layout::rowMode: text = layout::modeKeys[i].label; break;
                    default: text = layout::selectors[row - layout::rowType].labels[i]; break;
                }
                const bool back = row == layout::rowStep && i == 0, fwd = row == layout::rowStep && i == 1;
                const float tw = font.getStringWidthFloat (text), total = tw + ((back || fwd) ? 20.0f : 0.0f);
                float x = k.lx - total * 0.5f;
                g.setColour (col::ink);
                g.setFont (font);
                if (back) { drawSeek (g, x, k.ly + 3.0f, true); x += 20.0f; }
                g.drawText (text, juce::Rectangle<float> (x, k.ly, tw + 2.0f, 15.0f), juce::Justification::centredLeft, false);
                if (fwd) drawSeek (g, x + tw + 5.0f, k.ly + 3.0f, false);
            }
    }

    static void drawSeek (juce::Graphics& g, float x, float y, bool back)
    {
        g.setColour (juce::Colour (0xff1b1c1e));
        g.fillPath (svgPath (back ? "M7 0V9L0 4.5ZM15 0V9L8 4.5Z" : "M0 0V9L7 4.5ZM8 0V9L15 4.5Z"), juce::AffineTransform::translation (x, y));
    }

    void drawKnobLabels (juce::Graphics& g) const
    {
        g.setColour (col::ink);
        g.setFont (skin.label (12.0f, 0.03f));
        for (auto& k : layout::knobs)
            if (juce::String (k.label).isNotEmpty())
                g.drawText (k.label, juce::Rectangle<float> (k.lx - 34.0f, k.ly + 11.0f, 68.0f, 15.0f), juce::Justification::centred, false);
    }

    // Tick marks round the big knob; the part the knob's overhang covers (a stadium shape) is left out.
    void drawMixScale (juce::Graphics& g) const
    {
        {
            juce::Graphics::ScopedSaveState ss (g);
            const juce::Point<float> a (150.0f, 150.0f), b (173.66f, 130.76f);
            const float radius = 101.16f, len = a.getDistanceFrom (b);
            juce::Path stadium, visible;
            stadium.addRoundedRectangle (-radius, -radius, len + 2.0f * radius, 2.0f * radius, radius);
            visible.setUsingNonZeroWinding (false);   // even-odd: the square minus the stadium
            visible.addRectangle (0.0f, 0.0f, 300.0f, 300.0f);
            visible.addPath (stadium, juce::AffineTransform::rotation (std::atan2 (b.y - a.y, b.x - a.x)).translated (a.x, a.y));
            const auto place = juce::AffineTransform::translation (1116.0f, 286.0f);
            g.reduceClipRegion (visible, place);
            g.setColour (juce::Colour (0xff1b1c1e));
            g.strokePath (svgPath (art::mixTicks), juce::PathStrokeType (1.4f), place);
        }
        g.setColour (col::ink);
        g.setFont (skin.label (13.0f));
        g.drawText ("dry", juce::Rectangle<float> (1131.0f, 542.0f, 50.0f, 15.0f), juce::Justification::centred, false);
        g.drawText ("wet", juce::Rectangle<float> (1351.0f, 542.0f, 50.0f, 15.0f), juce::Justification::centred, false);
    }

    const Skin& skin;
};
} // namespace schmerz::gui
