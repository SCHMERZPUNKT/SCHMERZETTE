# Changelog

All notable changes to SCHMERZETTE are listed here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and versions follow
[Semantic Versioning](https://semver.org/) (while the version is 0.x, a minor bump may change parameters or the state
format, and a patch bump is for fixes only).

## [Unreleased]

### Changed
- Renamed from SCHMERZ-CS to **SCHMERZETTE**. The plugin name, bundle ID (`com.schmerz.schmerzette`), plugin code (`Szet`),
  CMake targets and test options, window logotype and repository all changed. To a host this is a different plugin: sessions
  that used SCHMERZ-CS 0.1.0 will not find it, and presets move to `~/Library/SCHMERZETTE/Presets`.

- New look: the deck is now a 3D render (brushed steel, machined knobs, cream keys, a cassette in its bay) instead of a flat
  drawing. The window grows to 1440 x 740 (aspect ratio 1440:740), keys show a pressed render when on, and the knobs are
  the render with a turning pointer. Parameters, presets and state are unchanged.

### Fixed
- Wow and flutter: the phase wrap could loop forever on an infinite or very large phase (for example a sample rate of 0),
  which would freeze the audio thread. It now restarts at 0 or wraps with `fmod`, and a test covers it.

### Added
- A screenshot of the editor in the README (`docs/editor.png`), rendered by `SchmerzEditorTest`.

## [0.1.0] - 2026-12-28

First public version, released as SCHMERZ-CS. It builds and passes its tests; it has not been used in a DAW yet.

### Added
- The effect chain: Input Gain, Cassette EQ, wow and flutter, noise and dropouts, Quality, five distortion types
  (Tube, Diode, Soft Clip, Saturation, Downsample), Mono, a limiter and Output Gain, with Dry/Wet stages and Enable
  switches. 26 automatable parameters.
- Bypass is a real parameter and the host's bypass, with a 10 ms fade.
- The tape-deck editor: turning reels, two VU meters that follow the output, a control for every parameter, and a
  window that resizes with its shape kept.
- A preset bar: library menu, favourites, save, reset to saved, previous and next, and an italic name when the sound
  has changed. Presets are `.schmerz` files in `~/Library/SCHMERZ-CS/Presets`; Init is built in.
- Tests: ten pure-DSP tests and four JUCE tests (presets, editor, state, host smoke test).

[Unreleased]: https://github.com/SCHMERZPUNKT/SCHMERZETTE/compare/v0.1.0...HEAD
[0.1.0]: https://github.com/SCHMERZPUNKT/SCHMERZETTE/releases/tag/v0.1.0
