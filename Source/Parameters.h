// Parameter and state IDs used across the plugin, plus the host-visible parameter specs (ranges and defaults).
#pragma once

namespace schmerz::ids
{
// Effect enables and global switches
inline constexpr auto bypass          = "Bypass";
inline constexpr auto enableDistortion = "Enable Distortion";
inline constexpr auto enableDropouts  = "Enable Dropouts";
inline constexpr auto enableNoise     = "Enable Noise";
inline constexpr auto enableWowFlutter = "Enable wow/flutter";
inline constexpr auto resamplerOnOff  = "Resampler On/Off";
inline constexpr auto dropoutsOnOff  = "D/O";
inline constexpr auto enableCassette  = "Enable Cassette";

// Gain stages
inline constexpr auto gainInput       = "gainInput_Gain";
inline constexpr auto gainInputLeft   = "gainInput_LeftVolume";
inline constexpr auto gainInputRight  = "gainInput_RightVolume";
inline constexpr auto gainOutput      = "gainOutput_Gain";
inline constexpr auto gainOutputRight = "gainOutput_RightVolume";
inline constexpr auto gainOutputLeft  = "gainOutput_LeftVolume";

// Dry/wet
inline constexpr auto dryWetGlobal     = "dryWetGlobal_DryWetValue";
inline constexpr auto dryWetCassette   = "dryWetCassette_DryWetValue";
inline constexpr auto dryWetDistortion = "dryWetDistortion_DryWetValue";

// Distortion
inline constexpr auto distDrive        = "Distortion_Drive";
inline constexpr auto distTone         = "Distortion_Tone";
inline constexpr auto distType         = "Distortion_Type";
inline constexpr auto distTube         = "Distortion_TubeOnOff";
inline constexpr auto distDiode        = "Distortion_DiodeOnOff";
inline constexpr auto distSoftClip     = "Distortion_SoftClipOnOff";
inline constexpr auto distSaturation   = "Distortion_SaturationOnOff";
inline constexpr auto distDownsample   = "Distortion_DownsampleOnOff";

// Dropouts, wobble (wow/flutter), mono, quality, noise
inline constexpr auto dropoutsAmount   = "Dropouts_Amount";
inline constexpr auto wowRate          = "wobble_WowRate";
inline constexpr auto wowDepth         = "wobble_WowDepth";
inline constexpr auto flutterRate      = "wobble_FlutterRate";
inline constexpr auto flutterDepth     = "wobble_FlutterDepth";
inline constexpr auto mono             = "Mono_Mono";
inline constexpr auto quality          = "Quality_Quality";
inline constexpr auto noiseVolume      = "WhiteNoise_Volume";
inline constexpr auto noiseType        = "WhiteNoise_Type";
inline constexpr auto noise1           = "WhiteNoise_Noise1";
inline constexpr auto noise2           = "WhiteNoise_Noise2";
inline constexpr auto noise3           = "WhiteNoise_Noise3";
inline constexpr auto noise4           = "WhiteNoise_Noise4";
} // namespace schmerz::ids

// ---------------------------------------------------------------------------------------------
// Host-visible parameter specs. The ParameterID is the display name.
// ---------------------------------------------------------------------------------------------
namespace schmerz::specs
{
struct FloatSpec
{
    const char* id;    // ParameterID == display name
    float min, max, defaultValue, skew;
};

// Wobble (wow/flutter). Units are not set; the values are used as raw rates and depths.
inline constexpr FloatSpec wowRate      { "Wow Rate",      0.5f,  5.0f,  0.5f, 1.0f };
inline constexpr FloatSpec wowDepth     { "Wow Depth",     0.0f,  1.0f,  0.0f, 1.0f };
inline constexpr FloatSpec flutterRate  { "Flutter Rate",  8.0f,  20.0f, 8.0f, 1.0f };
inline constexpr FloatSpec flutterDepth { "Flutter Depth", 0.0f,  1.0f,  0.0f, 1.0f };

// Dry/wet stages (DryWetChain). Range 0..1, default 1.
inline constexpr FloatSpec dryWetGlobal     { "Global Dry/Wet",          0.0f, 1.0f, 1.0f, 1.0f };
inline constexpr FloatSpec dryWetCassette   { "CassetteDryWet Dry/Wet", 0.0f, 1.0f, 1.0f, 1.0f };
inline constexpr FloatSpec dryWetDistortion { "Distortion Dry/Wet",     0.0f, 1.0f, 1.0f, 1.0f };

// Gain stages. Range -40..+15 dB, default 0 dB, skew 2.0.
inline constexpr FloatSpec gainInput  { "Input Gain",  -40.0f, 15.0f, 0.0f, 2.0f };
inline constexpr FloatSpec gainOutput { "Output Gain", -40.0f, 15.0f, 0.0f, 2.0f };

// Mono. Range 0..1, default 0.
inline constexpr FloatSpec mono { "Mono", 0.0f, 1.0f, 0.0f, 1.0f };

// Dropouts. Range 0..1, default 0.
inline constexpr FloatSpec dropoutsAmount { "Amount", 0.0f, 1.0f, 0.0f, 1.0f };

// Quality. Range 0..1, default 1.
inline constexpr FloatSpec quality { "Quality", 0.0f, 1.0f, 1.0f, 1.0f };

// Distortion. Drive and tone range 0..1; drive defaults to 0, tone to 0.5.
// Type choice items are listed in index order; the default is index 0.
inline constexpr FloatSpec distDrive { "Drive", 0.0f, 1.0f, 0.0f, 1.0f };
inline constexpr FloatSpec distTone  { "Tone",  0.0f, 1.0f, 0.5f, 1.0f };
inline constexpr const char* distTypeName = "Type";
inline constexpr const char* distTypeItems[5] { "Tube", "Diode", "Soft Clip", "Saturation", "Downsample" };

// WhiteNoise. Volume range 0..0.018, default 0. Display text: labels::noiseVolume (value / 0.018, 2 decimals).
// Choice items are listed in index order; the default is index 0.
inline constexpr FloatSpec noiseVolume { "Volume", 0.0f, 0.018f, 0.0f, 1.0f };
inline constexpr const char* noiseTypeName = "Noise Type";
inline constexpr const char* noiseTypeItems[4] { "Noise I", "Noise II", "Noise III", "Noise IV" };
} // namespace schmerz::specs
