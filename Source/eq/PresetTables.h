// Band tables for the EQ presets (I..IV) and the noise presets (I..IV).
//   frequencyHz, q: centre or corner frequency and Q of the band.
//   type: IIR design selector used by engine::effects::eq::Equalizer::updateBands:
//            0 HP 2nd order (tan)   1 low shelf (A = sqrt(gain))   2 peaking (A = sqrt(gain))
//            3 high shelf           4 LP 2nd order (cot)           5 LP 1st order (tan)
//            6 Butterworth LP, order in the band's order field   7 Butterworth HP, same (no preset uses 6 or 7)
//   expArg: exponent of a 10^x term, used for the band's extra parameter when hasExpArg is set (see EqPresets.h).
//           Linear gain is 1.0 for every band.
//   enabled: initial enabled state. changeBandValues overwrites it per sample rate (Presets.h).
#pragma once

namespace schmerz::eq::tables
{
struct BandRow
{
    float frequencyHz;
    float q;
    int   type;         // IIR design selector (see above)
    bool  hasExpArg;    // whether a 10^expArg term applies
    float expArg;       // its exponent (0 when hasExpArg is false)
    bool  enabled;      // initial enabled state
};

// EQ preset I (5 bands)
inline constexpr BandRow eqPresetI[] = {
    { 327.0f, 1.1f, 0, false, 0.0f, true },
    { 7.78e+03f, 2.1f, 2, true, 0.395f, true },
    { 6.87e+03f, 2.1f, 2, true, -0.645f, true },
    { 487.0f, 1.1f, 2, true, -0.15f, true },
    { 3.88e+03f, 1.1f, 4, false, 0.0f, true },
};

// EQ preset II (6 bands)
inline constexpr BandRow eqPresetII[] = {
    { 203.0f, 1.1f, 0, true, 0.2f, true },
    { 1.63e+03f, 1.0f, 1, true, -0.22f, true },
    { 2.2e+02f, 1.1f, 2, true, -0.16f, true },
    { 1.258e+04f, 2.1f, 2, true, -0.41f, true },
    { 6.81e+03f, 2.1f, 3, true, 0.125f, true },
    { 8.75e+03f, 2.1f, 4, true, 0.2f, true },
};

// EQ preset III (6 bands)
inline constexpr BandRow eqPresetIII[] = {
    { 2.3e+02f, 1.1f, 0, false, 0.0f, true },
    { 1.15e+03f, 1.0f, 1, true, -0.15f, true },
    { 8.68e+03f, 3.1f, 2, true, 0.465f, true },
    { 1.123e+04f, 2.1f, 2, true, -0.93f, true },
    { 6.35e+03f, 1.1f, 3, true, -0.35f, true },
    { 7.25e+03f, 1.1f, 4, false, 0.0f, true },
};

// EQ preset IV (6 bands)
inline constexpr BandRow eqPresetIV[] = {
    { 4.6e+02f, 1.1f, 0, true, 0.2f, true },
    { 1.84e+03f, 1.0f, 1, true, -0.175f, true },
    { 6.35e+03f, 1.1f, 2, true, 0.63f, true },
    { 9.46e+03f, 3.1f, 2, true, 0.55f, true },
    { 1.608e+04f, 2.1f, 2, true, -1.0f, true },
    { 5.65e+03f, 1.1f, 4, true, 0.2f, true },
};

// Noise preset I (6 bands)
inline constexpr BandRow noisePresetI[] = {
    { 822.0f, 1.1f, 0, false, 0.0f, true },
    { 2.5e+02f, 0.707f, 1, true, 0.0f, true },
    { 8.03e+03f, 1.1f, 2, true, -1.165f, true },
    { 2.28e+03f, 1.1f, 2, true, -0.3f, true },
    { 4.07e+03f, 1.1f, 3, true, -0.15f, true },
    { 1.018e+04f, 1.1f, 4, false, 0.0f, true },
};

// Noise preset II (6 bands)
inline constexpr BandRow noisePresetII[] = {
    { 81.0f, 1.1f, 0, false, 0.0f, true },
    { 815.0f, 0.707f, 1, true, 0.35f, true },
    { 848.0f, 1.1f, 2, true, -0.395f, true },
    { 332.0f, 1.1f, 2, true, -0.335f, true },
    { 2.71e+03f, 1.1f, 3, true, -0.28f, true },
    { 1.464e+04f, 1.1f, 4, false, 0.0f, true },
};

// Noise preset III (6 bands)
inline constexpr BandRow noisePresetIII[] = {
    { 2e+01f, 1.1f, 0, false, 0.0f, true },
    { 1.06e+03f, 0.707f, 1, true, 0.315f, true },
    { 1.79e+03f, 1.1f, 2, true, -0.3f, true },
    { 4.91e+03f, 1.1f, 2, true, 0.09f, true },
    { 4.01e+03f, 1.1f, 3, true, -1.2f, true },
    { 1.044e+04f, 1.1f, 4, false, 0.0f, true },
};

// Noise preset IV (6 bands)
inline constexpr BandRow noisePresetIV[] = {
    { 909.0f, 5.1f, 2, true, 0.55f, true },
    { 237.0f, 3.1f, 2, true, 0.845f, true },
    { 1.01e+03f, 0.707f, 5, true, 0.0f, true },
    { 4.17e+03f, 2.1f, 2, true, -1.2f, true },
    { 4.21e+03f, 1.1f, 3, true, -1.2f, true },
    { 2.33e+03f, 1.1f, 4, false, 0.0f, true },
};

} // namespace schmerz::eq::tables
