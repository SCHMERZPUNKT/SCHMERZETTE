// The editor's controls and display parts. All sizes are in design pixels; the whole editor is scaled by a transform.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Skin.h"

namespace schmerz::gui
{
// A rotary control drawn as the dial image with a dark pointer. The slider is attached to a parameter by the editor.
class DialKnob final : public juce::Slider
{
public:
    DialKnob (const Skin& s, bool bigKnob) : skin (s), big (bigKnob)
    {
        setSliderStyle (juce::Slider::RotaryVerticalDrag);
        setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        setMouseDragSensitivity (220);
        setScrollWheelEnabled (true);
        setWantsKeyboardFocus (false);
    }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (skin.dial, b);
        const auto c = b.getCentre();
        const float prop = (float) valueToProportionOfLength (getValue());
        const float angle = juce::degreesToRadians (-135.0f + prop * 270.0f);
        juce::Path p;
        p.addRoundedRectangle (c.x - 1.5f, b.getY() + b.getHeight() * (big ? 0.03f : 0.04f), 3.0f, b.getHeight() * (big ? 0.11f : 0.25f), 2.0f);
        g.setColour (juce::Colour (0xff1d1d1c));
        g.fillPath (p, juce::AffineTransform::rotation (angle, c.x, c.y));
    }

private:
    const Skin& skin;
    bool big;
};

// A cream key. A toggle shows its lamp when on; a momentary key (prev / next) only goes down while pressed.
class KeyButton final : public juce::Button
{
public:
    KeyButton (const juce::String& name, bool latching) : juce::Button (name), latches (latching)
    {
        setClickingTogglesState (latching);
        setWantsKeyboardFocus (false);
    }

    void paintButton (juce::Graphics& g, bool, bool isDown) override
    {
        const bool on = latches && getToggleState();
        drawKey (g, getLocalBounds().toFloat(), 6.0f, on || (! latches && isDown), 17.0f, on);
    }

private:
    bool latches;
};

// A row of keys that selects one value of a choice parameter, with the chosen key's name underneath.
class SelectorStrip final : public juce::Component
{
public:
    SelectorStrip (const Skin& s, juce::AudioParameterChoice& choiceParam, const layout::SelectorSpec& spec)
        : skin (s), count (spec.count),
          attachment (choiceParam, [this] (float v) { index = juce::roundToInt (v); repaint(); })
    {
        for (int i = 0; i < count; ++i) { labels.add (spec.labels[i]); names.add (spec.names[i]); }
        attachment.sendInitialUpdate();
        setTitle (spec.title);
    }

    void paint (juce::Graphics& g) override
    {
        const auto slot = juce::Rectangle<float> (0.0f, 0.0f, layout::selectorW, 34.0f);
        drawSlot (g, slot, 7.0f);
        for (int i = 0; i < count; ++i)
            drawKey (g, keyRect (i), 4.0f, i == index, 8.0f, i == index);
        g.setColour (col::ink);
        g.setFont (skin.label (12.0f));
        for (int i = 0; i < count; ++i)
        {
            auto k = keyRect (i);
            g.drawText (labels[i], juce::Rectangle<float> (k.getX(), 40.0f, k.getWidth(), 15.0f), juce::Justification::centred, false);
        }
        g.drawText (names[juce::jlimit (0, count - 1, index)], juce::Rectangle<float> (0.0f, 59.0f, layout::selectorW, 15.0f), juce::Justification::centred, false);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        for (int i = 0; i < count; ++i)
            if (keyRect (i).expanded (1.0f, 3.0f).contains (e.position)) { attachment.setValueAsCompleteGesture ((float) i); return; }
    }

private:
    juce::Rectangle<float> keyRect (int i) const
    {
        const float w = (layout::selectorW - 6.0f - 2.0f * (float) (count - 1)) / (float) count;
        return { 3.0f + (float) i * (w + 2.0f), 3.0f, w, 28.0f };
    }

    const Skin& skin;
    int count, index = 0;
    juce::StringArray labels, names;
    juce::ParameterAttachment attachment;
};

// One of the cassette's two reels: a frame of a 12 x 12 sheet (144 frames, 2.5 degrees apart).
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
        g.setColour (juce::Colour (0xff1f2023));
        g.setFont (skin.label (13.0f));
        g.drawText (text, getLocalBounds().toFloat(), juce::Justification::centredLeft, true);
    }

private:
    const Skin& skin;
    juce::String text;
};

// A VU meter: the printed face and a needle. Needle angles are degrees from straight up; the scale runs from about -38 (-20 VU) to +45 (+3 VU).
class VuMeter final : public juce::Component
{
public:
    VuMeter (const Skin& s, const juce::String& caption) : skin (s), name (caption) { setInterceptsMouseClicks (false, false); }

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
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (skin.vu, getLocalBounds().toFloat());
        g.addTransform (juce::AffineTransform::scale ((float) getWidth() / 186.0f));   // the rest is drawn on a 186 x 186 grid
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (16, 18, 154, 98);
            const juce::Point<float> pivot (93.0f, 126.0f);
            const auto rot = juce::AffineTransform::rotation (juce::degreesToRadians (angle), pivot.x, pivot.y);
            juce::Path needle;
            needle.startNewSubPath (pivot);
            needle.lineTo (93.0f, 39.0f);
            g.setColour (juce::Colour (0xff1a0e00).withAlpha (0.28f));
            g.strokePath (needle, juce::PathStrokeType (1.8f), rot.followedBy (juce::AffineTransform::translation (1.6f, 2.2f)));
            g.setColour (juce::Colour (0xff16100c));
            g.strokePath (needle, juce::PathStrokeType (1.0f), rot);
            juce::ColourGradient glass (juce::Colours::white.withAlpha (0.2f), 16.0f, 18.0f, juce::Colours::transparentWhite, 170.0f, 116.0f, false);
            glass.addColour (0.36, juce::Colours::white.withAlpha (0.03f));
            glass.addColour (0.365, juce::Colours::transparentWhite);
            g.setGradientFill (glass);
            g.fillRect (16.0f, 18.0f, 154.0f, 98.0f);
        }
        g.setColour (juce::Colour (0xff101112));
        g.fillEllipse (85.0f, 147.0f, 16.0f, 16.0f);
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.strokePath (svgPath ("M85.5 158a8 8 0 0 0 15 0"), juce::PathStrokeType (0.8f));
        g.setColour (col::ink);
        g.setFont (skin.label (12.0f, 0.04f));
        g.drawText (name, juce::Rectangle<float> (0.0f, 165.0f, 186.0f, 15.0f), juce::Justification::centred, false);
    }

private:
    const Skin& skin;
    juce::String name;
    float angle = -45.0f;
};

// Everything that never changes: faceplate, cassette bay, key recesses and their labels, headers, dial scale, brand.
class Background final : public juce::Component
{
public:
    explicit Background (const Skin& s) : skin (s) { setInterceptsMouseClicks (false, false); setOpaque (true); setBufferedToImage (true); }

    void paint (juce::Graphics& g) override
    {
        using juce::Rectangle;
        g.fillAll (col::panel);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);

        // faceplate
        const Rectangle<float> face (0.0f, layout::faceTop, (float) layout::width, (float) layout::height - layout::faceTop);
        g.drawImage (skin.face, face);
        g.setColour (juce::Colours::white.withAlpha (0.7f));
        g.drawRect (face, 1.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, 0, face.getBottom() - 5.0f, juce::Colours::black.withAlpha (0.1f), 0, face.getBottom(), false));
        g.fillRect (face.withTop (face.getBottom() - 5.0f));

        drawBay (g);
        drawKeyRecesses (g);
        drawMeterShadows (g);

        for (auto& h : layout::headers) drawHeader (g, h.x, h.y, h.w, h.text);
        for (auto& s : layout::selectors) drawHeader (g, s.x, 548.0f, layout::selectorW, s.title);
        drawMixScale (g);
        drawKnobBases (g);
        drawBrand (g);
    }

private:
    void drawBay (juce::Graphics& g) const
    {
        const auto bay = svgPath ("M0 128a16 16 0 0 1 16-16H22V14a10 10 0 0 1 10-10H388a10 10 0 0 1 10 10V112H404a16 16 0 0 1 16 16V212a16 16 0 0 1-16 16H16a16 16 0 0 1-16-16Z");
        const float ox = 44.0f, oy = layout::faceTop + 40.0f;
        g.setColour (juce::Colours::white.withAlpha (0.7f));
        g.fillPath (bay, juce::AffineTransform::translation (ox, oy + 1.5f));
        g.setColour (juce::Colour (0xff161615));
        g.fillPath (bay, juce::AffineTransform::translation (ox, oy));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1c1c1b), 0, oy + 116.0f, juce::Colour (0xff383836), 0, oy + 224.0f, false));
        g.fillRoundedRectangle (ox + 4.0f, oy + 116.0f, 412.0f, 108.0f, 12.0f);
        g.setColour (juce::Colour (0xff121211));
        g.fillRect (ox + 24.0f, oy + 110.0f, 372.0f, 118.0f);

        // the cassette
        juce::Path card;
        const juce::Rectangle<float> cr (ox + 32.0f, oy + 9.0f, 356.0f, 222.5f);
        card.addRoundedRectangle (cr, 9.0f);
        juce::DropShadow (juce::Colours::black.withAlpha (0.7f), 6, { 0, 3 }).drawForPath (g, card);
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (card, {});
            g.drawImage (skin.cassette, cr);
        }

        // the ledges over the cassette
        auto ledge = [&] (juce::Rectangle<float> area) { juce::ColourGradient gr (juce::Colour (0xff454543), 0, area.getY(), juce::Colour (0xff282827), 0, area.getBottom(), false);
                                                         gr.addColour (0.2, juce::Colour (0xff363634)); return gr; };
        juce::Path top;
        top.addRoundedRectangle (ox + 177.0f, oy, 66.0f, 16.0f, 3.0f);
        g.setGradientFill (ledge ({ ox + 177.0f, oy, 66.0f, 16.0f }));
        g.fillPath (top);
        const auto lower = svgPath ("M10 229H410V252H403V263a5 5 0 0 1-5 5H22a5 5 0 0 1-5-5V252H10Z");
        g.setGradientFill (ledge ({ ox, oy + 229.0f, 420.0f, 39.0f }));
        g.fillPath (lower, juce::AffineTransform::translation (ox, oy));
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawLine (ox + 17.0f, oy + 252.5f, ox + 403.0f, oy + 252.5f, 1.0f);
    }

    void drawKeyRecesses (juce::Graphics& g) const
    {
        g.setColour (col::ink);
        g.setFont (skin.label (12.0f));
        drawSlot (g, { 44.0f, 396.0f, 420.0f, 72.0f }, 9.0f);
        const float keyW = (414.0f - 15.0f) / 6.0f;
        for (int i = 0; i < 6; ++i)
        {
            g.setColour (col::ink);
            g.drawText (layout::mainKeys[i].label, juce::Rectangle<float> (47.0f + (float) i * (keyW + 3.0f), 477.0f, keyW, 15.0f), juce::Justification::centred, false);
        }
        const float ys[] = { 96.0f, 196.0f }, labelY[] = { 174.0f, 274.0f };
        for (int row = 0; row < 2; ++row)
        {
            drawSlot (g, { 516.0f, ys[row], 140.0f, 70.0f }, 9.0f);
            const float w = (134.0f - 3.0f) * 0.5f;
            for (int k = 0; k < 2; ++k)
            {
                const juce::Rectangle<float> cell (519.0f + (float) k * (w + 3.0f), labelY[row], w, 15.0f);
                const juce::String text = row == 0 ? (k == 0 ? "prev" : "next") : layout::modeKeys[k].label;
                const float tw = skin.label (12.0f).getStringWidthFloat (text);
                const bool back = row == 0 && k == 0, fwd = row == 0 && k == 1;
                const float total = tw + ((back || fwd) ? 20.0f : 0.0f);
                float x = cell.getCentreX() - total * 0.5f;
                g.setColour (col::ink);
                if (back) { drawSeek (g, x, cell.getY() + 3.0f, true); x += 20.0f; }
                g.setFont (skin.label (12.0f));
                g.drawText (text, juce::Rectangle<float> (x, cell.getY(), tw + 2.0f, 15.0f), juce::Justification::centredLeft, false);
                if (fwd) drawSeek (g, x + tw + 5.0f, cell.getY() + 3.0f, false);
            }
        }
    }

    static void drawSeek (juce::Graphics& g, float x, float y, bool back)
    {
        g.setColour (juce::Colour (0xff3b3c40));
        g.fillPath (svgPath (back ? "M7 0V9L0 4.5ZM15 0V9L8 4.5Z" : "M0 0V9L7 4.5ZM8 0V9L15 4.5Z"), juce::AffineTransform::translation (x, y));
    }

    void drawMeterShadows (juce::Graphics& g) const
    {
        for (float x : { 680.0f, 888.0f })
        {
            juce::Path p;
            p.addRoundedRectangle (x, layout::faceTop + 40.0f, 188.0f, 188.0f, 3.0f);
            juce::DropShadow (juce::Colours::black.withAlpha (0.38f), 7, { 0, 4 }).drawForPath (g, p);
            juce::DropShadow (juce::Colours::black.withAlpha (0.4f), 2, { 0, 1 }).drawForPath (g, p);
        }
    }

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

    void drawMixScale (juce::Graphics& g) const
    {
        g.setColour (juce::Colour (0xff2b2c2f));
        g.strokePath (svgPath (art::mixTicks), juce::PathStrokeType (1.4f), juce::AffineTransform::translation (1126.0f, layout::faceTop + 272.0f));
        g.setColour (col::ink);
        g.setFont (skin.label (13.0f));
        g.drawText ("dry", juce::Rectangle<float> (1141.0f, layout::faceTop + 510.0f, 50.0f, 15.0f), juce::Justification::centred, false);
        g.drawText ("wet", juce::Rectangle<float> (1341.0f, layout::faceTop + 510.0f, 50.0f, 15.0f), juce::Justification::centred, false);
    }

    void drawKnobBases (juce::Graphics& g) const
    {
        for (auto& k : layout::knobs)
        {
            juce::Path p;
            p.addEllipse (k.cx - k.size * 0.5f, k.cy - k.size * 0.5f, k.size, k.size);
            juce::DropShadow (juce::Colours::black.withAlpha (0.55f), 8, { 0, 5 }).drawForPath (g, p);
            g.setColour (juce::Colours::white.withAlpha (0.5f));
            g.fillEllipse (k.cx - k.size * 0.5f, k.cy - k.size * 0.5f + 1.0f, k.size, k.size);
            if (juce::String (k.label).isNotEmpty())
            {
                g.setColour (col::ink);
                g.setFont (skin.label (12.0f, 0.03f));
                g.drawText (k.label, juce::Rectangle<float> (k.cx - 34.0f, k.cy + k.size * 0.5f + 7.0f, 68.0f, 15.0f), juce::Justification::centred, false);
            }
        }
    }

    void drawBrand (juce::Graphics& g) const
    {
        g.setColour (juce::Colour (0xff16171a));
        const float es = 46.0f / 647.0f;
        g.fillPath (svgPath (art::emblem), juce::AffineTransform::translation (-300.0f, -106.0f).scaled (es).translated (1136.0f, layout::faceTop + 40.0f));
        const float ws = 198.0f / 6427.0f;   // the logotype's viewBox is 6427 wide (see Artwork.h)
        g.fillPath (svgPath (art::wordmark), juce::AffineTransform::translation (-33.0f, 8.0f).scaled (ws).translated (1200.0f, layout::faceTop + 50.0f));
        g.setColour (col::ink);
        g.setFont (skin.label (13.0f));
        g.drawText ("stereo cassette tape deck", juce::Rectangle<float> (1200.0f, layout::faceTop + 84.0f, 240.0f, 15.0f), juce::Justification::centredLeft, false);
        g.drawText ("model se-1", juce::Rectangle<float> (1200.0f, layout::faceTop + 102.0f, 240.0f, 15.0f), juce::Justification::centredLeft, false);
    }

    const Skin& skin;
};
} // namespace schmerz::gui
