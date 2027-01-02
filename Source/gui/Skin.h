// The editor's look: layout in design pixels, images, fonts and colours. The editor is designed on a 1440 x 740 canvas and scaled as a
// whole: a 56 px preset bar on top of a 1440 x 684 rendered deck. Every coordinate below is relative to the deck ("scene" coordinates);
// add layout::faceTop to y to get a position on the canvas.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"
#include "Artwork.h"

namespace schmerz::gui
{
namespace layout
{
inline constexpr int width = 1440, height = 740, barHeight = 56;
inline constexpr float faceTop = 56.0f;

// A knob's cap: centre and radius as the render shows it, and the anchor of its label.
struct KnobSpec { const char* label; const char* paramId; float cx, cy, r, lx, ly; };
inline const KnobSpec knobs[] = {
    { "drive",     "Drive",                    538.99f, 328.73f,  25.71f,  544,  369 },
    { "tone",      "Tone",                     606.87f, 328.73f,  25.71f,  610,  369 },
    { "dist mix",  "Distortion Dry/Wet",       538.99f, 429.53f,  25.71f,  544,  467 },
    { "wow rate",  "Wow Rate",                 689.15f, 328.73f,  25.71f,  690,  369 },
    { "wow depth", "Wow Depth",                757.03f, 328.73f,  25.71f,  756,  369 },
    { "flt rate",  "Flutter Rate",             689.15f, 429.53f,  25.71f,  690,  467 },
    { "flt depth", "Flutter Depth",            757.03f, 429.53f,  25.71f,  756,  467 },
    { "quality",   "Quality",                  839.30f, 328.73f,  25.71f,  836,  369 },
    { "tape mix",  "CassetteDryWet Dry/Wet",   907.18f, 328.73f,  25.71f,  902,  369 },
    { "mono",      "Mono",                     839.30f, 429.53f,  25.71f,  836,  467 },
    { "noise lvl", "Volume",                   989.46f, 328.73f,  25.71f,  982,  369 },
    { "dropout",   "Amount",                  1057.34f, 328.73f,  25.71f, 1048,  369 },
    { "input",     "Input Gain",               136.96f, 564.79f,  29.87f,  154,  603 },
    { "output",    "Output Gain",              342.98f, 564.79f,  29.87f,  354,  603 },
    { "",          "Global Dry/Wet",          1289.66f, 416.76f, 100.16f, 1266,  532 }
};
inline bool isBig (const KnobSpec& k) { return k.r > 60.0f; }

struct KeySpec { const char* label; const char* paramId; };
inline const KeySpec mainKeys[] = {
    { "bypass", "Bypass" }, { "dist", "Enable Distortion" }, { "wow/flt", "Enable wow/flutter" },
    { "cassette", "Enable Cassette" }, { "noise", "Enable Noise" }, { "dropout", "Enable Dropouts" }
};
inline const KeySpec modeKeys[] = { { "resampler", "Resampler On/Off" }, { "d/o", "D/O" } };

// Every key on the deck: the rectangle of its cap in the render (the part that is swapped when it is pressed) and the anchor of its label.
struct KeyRect { float x, y, w, h, lx, ly; };
enum Row { rowMain, rowStep, rowMode, rowType, rowEq, rowNoise, rowCount };
inline constexpr int keyCounts[rowCount] = { 6, 2, 2, 5, 4, 4 };
inline constexpr KeyRect keyRects[rowCount][6] = {
    { { 34.5f, 338.5f, 76.5f, 86.5f, 80.2f, 430 }, { 111.0f, 338.5f, 70.0f, 86.5f, 149.8f, 430 }, { 181.0f, 338.5f, 70.0f, 86.5f, 219.2f, 430 },
      { 251.0f, 338.5f, 69.5f, 86.5f, 288.8f, 430 }, { 320.5f, 338.5f, 70.0f, 86.5f, 358.2f, 430 }, { 390.5f, 338.5f, 77.0f, 86.5f, 427.8f, 430 } },
    { { 509.5f, 36.0f, 75.5f, 87.0f, 551.8f, 128 }, { 585.0f, 36.0f, 75.5f, 87.0f, 620.2f, 128 } },
    { { 509.5f, 141.0f, 75.5f, 86.0f, 551.8f, 232 }, { 585.0f, 141.0f, 75.5f, 86.0f, 620.2f, 232 } },
    { { 510.0f, 534.5f, 31.0f, 46.5f, 529.8f, 582 }, { 540.0f, 534.5f, 25.0f, 46.5f, 553.4f, 582 }, { 564.0f, 534.5f, 24.5f, 46.5f, 577.0f, 582 },
      { 587.5f, 534.5f, 25.0f, 46.5f, 600.6f, 582 }, { 611.5f, 534.5f, 31.0f, 46.5f, 624.2f, 582 } },
    { { 803.5f, 534.5f, 37.0f, 46.5f, 824.8f, 582 }, { 839.5f, 534.5f, 31.0f, 46.5f, 854.2f, 582 }, { 869.0f, 534.5f, 31.0f, 46.5f, 883.8f, 582 },
      { 899.0f, 534.5f, 37.0f, 46.5f, 913.2f, 582 } },
    { { 950.0f, 534.5f, 37.5f, 46.5f, 970.8f, 582 }, { 986.5f, 534.5f, 30.5f, 46.5f, 1000.2f, 582 }, { 1016.0f, 534.5f, 30.5f, 46.5f, 1029.8f, 582 },
      { 1045.5f, 534.5f, 37.5f, 46.5f, 1059.2f, 582 } }
};

struct Header { float x, y, w; const char* text; };
inline const Header headers[] = {
    { 516, 282, 122, "distortion" }, { 662, 282, 122, "wow/flutter" }, { 808, 282, 122, "cassette" }, { 954, 282, 122, "noise" },
    { 44, 512, 420, "level" }, { 516, 512, 122, "type" }, { 808, 512, 122, "eq" }, { 954, 512, 122, "noise type" },
    { 1136, 282, 260, "global dry/wet" }
};

// labels: the text under each key; names: what is printed under the strip for the chosen key.
struct SelectorSpec { const char* title; const char* paramId; float x; int count; const char* labels[5]; const char* names[5]; };
inline const SelectorSpec selectors[] = {
    { "type",       "Type",       516, 5, { "1", "2", "3", "4", "5" },  { "tube", "diode", "soft clip", "saturation", "downsample" } },
    { "eq",         "EQ1-4",      808, 4, { "1", "2", "3", "4" },       { "eq 1", "eq 2", "eq 3", "eq 4" } },
    { "noise type", "Noise Type", 954, 4, { "I", "II", "III", "IV" },   { "noise i", "noise ii", "noise iii", "noise iv" } }
};
inline constexpr float selectorNameY = 600, selectorW = 122;
} // namespace layout

namespace col
{
inline const juce::Colour ink { 0xff121315 };
inline const juce::Colour panel { 0xff161618 };
inline const juce::Colour orange { 0xfff08a24 };
} // namespace col

struct Skin
{
    Skin()
    {
        auto img = [] (const void* d, int n) { return juce::ImageCache::getFromMemory (d, n); };
        scene     = img (BinaryData::scene_jpg, BinaryData::scene_jpgSize);
        keysDown  = img (BinaryData::keys_down_jpg, BinaryData::keys_down_jpgSize);
        keysUp    = img (BinaryData::keys_up_jpg, BinaryData::keys_up_jpgSize);
        reelLeft  = img (BinaryData::reel_left_jpg, BinaryData::reel_left_jpgSize);
        reelRight = img (BinaryData::reel_right_jpg, BinaryData::reel_right_jpgSize);
        grotesk       = juce::Typeface::createSystemTypefaceFor (BinaryData::SchibstedGroteskRegular_ttf, (size_t) BinaryData::SchibstedGroteskRegular_ttfSize);
        barlowMedium  = juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowMedium_ttf, (size_t) BinaryData::BarlowMedium_ttfSize);
        barlowSemi    = juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowSemiBold_ttf, (size_t) BinaryData::BarlowSemiBold_ttfSize);
    }

    // scene: the whole deck, everything raised (2880 x 1368, twice the design size). keysDown / keysUp: the same render with every key
    // pressed, drawn with the neighbour on that side pressed too (down) or raised (up). The reels are 12 x 12 sheets of frames.
    juce::Image scene, keysDown, keysUp, reelLeft, reelRight;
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
} // namespace schmerz::gui
