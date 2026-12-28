// The editor's look: layout in design pixels (the editor is designed on a 1440 x 676 canvas and scaled as a whole), images, fonts,
// colours, and the drawing helpers for keys and slots.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"
#include "Artwork.h"

namespace schmerz::gui
{
namespace layout
{
inline constexpr int width = 1440, height = 676, barHeight = 56;
inline constexpr float faceTop = 56.0f;   // the faceplate starts under the preset bar; most design coordinates are relative to it

struct KnobSpec { const char* label; const char* paramId; float cx, cy, size; bool big; };
// Centres are canvas coordinates (faceplate y + 56).
inline const KnobSpec knobs[] = {
    { "drive",     "Drive",                   544, 378, 50, false },
    { "tone",      "Tone",                    610, 378, 50, false },
    { "dist mix",  "Distortion Dry/Wet",      544, 472, 50, false },
    { "wow rate",  "Wow Rate",                690, 378, 50, false },
    { "wow depth", "Wow Depth",               756, 378, 50, false },
    { "flt rate",  "Flutter Rate",            690, 472, 50, false },
    { "flt depth", "Flutter Depth",           756, 472, 50, false },
    { "quality",   "Quality",                 836, 378, 50, false },
    { "tape mix",  "CassetteDryWet Dry/Wet",  902, 378, 50, false },
    { "mono",      "Mono",                    836, 472, 50, false },
    { "noise lvl", "Volume",                  982, 378, 50, false },
    { "dropout",   "Amount",                 1048, 378, 50, false },
    { "input",     "Input Gain",              154, 604, 58, false },
    { "output",    "Output Gain",             354, 604, 58, false },
    { "",          "Global Dry/Wet",         1266, 468, 192, true }
};

struct KeySpec { const char* label; const char* paramId; };
inline const KeySpec mainKeys[] = {
    { "bypass", "Bypass" }, { "dist", "Enable Distortion" }, { "wow/flt", "Enable wow/flutter" },
    { "cassette", "Enable Cassette" }, { "noise", "Enable Noise" }, { "dropout", "Enable Dropouts" }
};
inline const KeySpec modeKeys[] = { { "resampler", "Resampler On/Off" }, { "d/o", "D/O" } };

struct Header { float x, y, w; const char* text; };
inline const Header headers[] = {
    { 516, 320, 122, "distortion" }, { 662, 320, 122, "wow/flutter" }, { 808, 320, 122, "cassette" }, { 954, 320, 122, "noise" },
    { 44, 548, 420, "level" }, { 1136, 320, 260, "global dry/wet" }
};

// labels: the text on each key; names: what is printed under the strip for the chosen key.
struct SelectorSpec { const char* title; const char* paramId; float x; int count; const char* labels[5]; const char* names[5]; };
inline const SelectorSpec selectors[] = {
    { "type",       "Type",       516, 5, { "1", "2", "3", "4", "5" },  { "tube", "diode", "soft clip", "saturation", "downsample" } },
    { "eq",         "EQ1-4",      808, 4, { "1", "2", "3", "4" },       { "eq 1", "eq 2", "eq 3", "eq 4" } },
    { "noise type", "Noise Type", 954, 4, { "I", "II", "III", "IV" },   { "noise i", "noise ii", "noise iii", "noise iv" } }
};
inline constexpr float selectorY = 578, selectorW = 122, selectorH = 74;
} // namespace layout

namespace col
{
inline const juce::Colour ink { 0xff1b1c1e };
inline const juce::Colour panel { 0xff161618 };
inline const juce::Colour orange { 0xfff08a24 };
inline const juce::Colour dot { 0xffee9152 };
} // namespace col

struct Skin
{
    Skin()
    {
        auto img = [] (const void* d, int n) { return juce::ImageCache::getFromMemory (d, n); };
        face      = img (BinaryData::faceplate_jpg, BinaryData::faceplate_jpgSize);
        cassette  = img (BinaryData::cassette_jpg, BinaryData::cassette_jpgSize);
        vu        = img (BinaryData::vu_face_png, BinaryData::vu_face_pngSize);
        dial      = img (BinaryData::dial_png, BinaryData::dial_pngSize);
        reelLeft  = img (BinaryData::reel_left_png, BinaryData::reel_left_pngSize);
        reelRight = img (BinaryData::reel_right_png, BinaryData::reel_right_pngSize);
        grotesk       = juce::Typeface::createSystemTypefaceFor (BinaryData::SchibstedGroteskRegular_ttf, (size_t) BinaryData::SchibstedGroteskRegular_ttfSize);
        barlowMedium  = juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowMedium_ttf, (size_t) BinaryData::BarlowMedium_ttfSize);
        barlowSemi    = juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowSemiBold_ttf, (size_t) BinaryData::BarlowSemiBold_ttfSize);
    }

    juce::Image face, cassette, vu, dial, reelLeft, reelRight;
    juce::Typeface::Ptr grotesk, barlowMedium, barlowSemi;

    // Fonts take a CSS-style size (the em); JUCE sizes by ascent + descent, so scale by each face's (ascent + descent) / em.
    static juce::Font make (const juce::Typeface::Ptr& tf, float px, float spacingEm, float ascentPlusDescent)
    {
        juce::Font f (tf);
        f.setHeight (px * ascentPlusDescent);
        f.setExtraKerningFactor (spacingEm / ascentPlusDescent);
        return f;
    }
    juce::Font label (float px = 12.0f, float spacingEm = 0.045f) const { return make (grotesk, px, spacingEm, 1.2344f); }
    juce::Font barMedium (float px, float spacingEm = 0.0f) const { return make (barlowMedium, px, spacingEm, 1.2f); }
    juce::Font barSemi (float px, float spacingEm = 0.0f) const { return make (barlowSemi, px, spacingEm, 1.2f); }
};

inline juce::Path svgPath (const char* d) { return juce::Drawable::parseSVGPath (d); }

// A cream key. `down` is the pressed look; `dotOn` shows the orange lamp.
inline void drawKey (juce::Graphics& g, juce::Rectangle<float> r, float radius, bool down, float dotDiameter, bool dotOn)
{
    const auto top = juce::Colour (down ? 0xffe2e2e0 : 0xfff4f4f3), bottom = juce::Colour (down ? 0xffebebea : 0xffecedec);
    g.setGradientFill (juce::ColourGradient (top, r.getX(), r.getY(), bottom, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, radius);
    if (! down)
    {
        g.setColour (juce::Colours::white);
        g.drawLine (r.getX() + radius * 0.6f, r.getY() + 0.5f, r.getRight() - radius * 0.6f, r.getY() + 0.5f, 1.0f);
        g.setColour (juce::Colours::black.withAlpha (0.12f));
        g.drawLine (r.getX() + radius * 0.6f, r.getBottom() - 0.5f, r.getRight() - radius * 0.6f, r.getBottom() - 0.5f, 1.0f);
    }
    else
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path p;
        p.addRoundedRectangle (r, radius);
        g.reduceClipRegion (p, {});
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.22f), r.getX(), r.getY(), juce::Colours::transparentBlack, r.getX(), r.getY() + 7.0f, false));
        g.fillRect (r);
        g.setColour (juce::Colours::black.withAlpha (0.06f));
        g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.0f);
    }
    if (dotOn)
    {
        g.setColour (col::dot);
        g.fillEllipse (juce::Rectangle<float> (dotDiameter, dotDiameter).withCentre (r.getCentre()));
    }
}

// The dark recess the keys sit in.
inline void drawSlot (juce::Graphics& g, juce::Rectangle<float> r, float radius)
{
    g.setColour (juce::Colours::white.withAlpha (0.85f));
    g.fillRoundedRectangle (r.translated (0.0f, 1.0f), radius);
    g.setColour (juce::Colours::black.withAlpha (0.25f));
    g.drawRoundedRectangle (r.expanded (0.5f), radius + 0.5f, 1.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff141311), r.getX(), r.getY(), juce::Colour (0xff2b2925), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, radius);
    juce::Graphics::ScopedSaveState ss (g);
    juce::Path p;
    p.addRoundedRectangle (r, radius);
    g.reduceClipRegion (p, {});
    g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.8f), r.getX(), r.getY(), juce::Colours::transparentBlack, r.getX(), r.getY() + 5.0f, false));
    g.fillRect (r);
}
} // namespace schmerz::gui
