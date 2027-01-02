# SCHMERZETTE

A cassette-tape effect plugin (VST3) by [SCHMERZPUNKT](https://schmerz.pk). It runs your audio through a chain of tape
flaws and saturation: wow and flutter, noise, dropouts, a tape-style EQ, mono folding, five kinds of distortion, and a
limiter at the end. The editor is a tape deck, with reels that turn, two VU meters that follow the output, and a preset bar.

![The SCHMERZETTE editor: a rendered tape deck with a cassette, two VU meters, knobs, keys and a preset bar](docs/editor.png)

Built on [JUCE](https://juce.com) 7.0.8, in C++17.

**Status: early** (see [CHANGELOG.md](CHANGELOG.md) for the current version). It builds, passes its tests and loads in a test host. It has not been used in a DAW yet, and
only the macOS arm64 build has been tried. The plugin has not been compared against any reference by ear.

## What it does

The signal path, in order:

1. **Input Gain**
2. **Global Dry/Wet** group, which holds all of the following:
   1. **Cassette EQ** (EQ1-4), with its own **Cassette Dry/Wet**
   2. **Wobble**: wow and flutter, a modulated delay
   3. **Noise** and **Dropouts**, in either order (the *D/O* switch)
   4. **Quality**: a bandwidth control (an EQ that narrows the sound as Quality goes down)
   5. **Distortion**, with its own **Distortion Dry/Wet**
   6. **Mono**
   7. **Limiter**: peak limiter, 4:1 above -8 dB, 10 ms attack, 300 ms release. It is always on and has no controls.
3. **Output Gain**

The **Enable** switches take whole stages out of the path: Enable Cassette gates the EQ, Quality and Mono;
Enable wow/flutter gates Wobble; Enable Noise and Enable Dropouts gate those; Enable Distortion gates the distortion
stage. **Bypass** passes the input through untouched (with a 10 ms fade, and the chain is skipped while bypassed).

## Parameters

All 26 are automatable. The parameter ID is the name shown to the host.

| Group | Name | Type / range | Default |
|---|---|---|---|
| Global | Input Gain | -40 to +15 dB | 0 dB |
| Global | Output Gain | -40 to +15 dB | 0 dB |
| Global | Global Dry/Wet | 0 to 1 | 1 |
| Global | Bypass | on / off | off |
| Global | Resampler On/Off | on / off | off |
| Distortion | Enable Distortion | on / off | on |
| Distortion | Type | Tube, Diode, Soft Clip, Saturation, Downsample | Tube |
| Distortion | Drive | 0 to 1 | 0 |
| Distortion | Tone | 0 to 1 | 0.5 |
| Distortion | Distortion Dry/Wet | 0 to 1 | 1 |
| Wow / flutter | Enable wow/flutter | on / off | on |
| Wow / flutter | Wow Rate | 0.5 to 5 | 0.5 |
| Wow / flutter | Wow Depth | 0 to 1 | 0 |
| Wow / flutter | Flutter Rate | 8 to 20 | 8 |
| Wow / flutter | Flutter Depth | 0 to 1 | 0 |
| Cassette | Enable Cassette | on / off | on |
| Cassette | EQ1-4 | one of four EQ curves (I to IV) | I |
| Cassette | Quality | 0 to 1 | 1 |
| Cassette | CassetteDryWet Dry/Wet | 0 to 1 | 1 |
| Cassette | Mono | 0 (stereo) to 1 (mono) | 0 |
| Noise | Enable Noise | on / off | on |
| Noise | Noise Type | Noise I to IV | Noise I |
| Noise | Volume | 0 to 1 on the panel (an internal gain of 0 to 0.018) | 0 |
| Dropouts | Enable Dropouts | on / off | on |
| Dropouts | Amount | 0 to 1 | 0 |
| Dropouts | D/O | on / off: switches the order of Noise and Dropouts in the chain | on |

Wow and flutter rates are raw values; they have no unit label yet. *Resampler On/Off* selects a second routing of the
chain; both routes currently run the same processing, so it has no audible effect yet.

## Install

There are no release binaries yet, so build it (below), then copy `SCHMERZETTE.vst3` into your VST3 folder:

- macOS: `~/Library/Audio/Plug-Ins/VST3/`
- Windows: `C:\Program Files\Common Files\VST3\`
- Linux: `~/.vst3/`

The macOS build is ad-hoc signed and arm64 only. Windows and Linux have not been built.

## Using it

- **Knobs:** drag up or down, mouse wheel, or double-click to reset. A value bubble shows while you drag or hover.
- **Keys:** the six large keys are Bypass and the five Enables. *resampler* and *d/o* are the two small latching keys.
  *prev* and *next* step through the presets.
- **Selectors:** the three rows of numbered keys choose the distortion Type, the cassette EQ and the Noise Type.
  The chosen name is printed underneath.
- **Window:** resize from the bottom-right corner; the whole editor scales and keeps its shape. The size is remembered
  with the session.
- **Reels and meters:** the reels turn while the plugin is not bypassed. The VU needles show the output level, with
  0 VU at -18 dBFS RMS, and rest against the left pin when bypassed.

### Presets

The bar across the top works like the one in SCHMERZFETISCH:

- The **library** icon (or the name) opens a menu: favourites first, then every preset, and a shortcut to the folder.
- The **heart** marks the current preset as a favourite. A preset has to be saved first; Init can't be a favourite.
- **Save** writes the current sound under the current name. On *Init* or an unsaved sound it asks for a name first.
- **Reset** (the circular arrow, lit only when something has changed) goes back to the saved version.
- The arrows step through Init and the saved presets, wrapping round.
- When the sound differs from the loaded or saved preset, its name is shown in *italics*.

A preset is the value of every parameter except Bypass. **Init** is built in and holds all the defaults; there are no
other factory presets yet. Presets are small XML files (`.schmerz`) in `~/Library/SCHMERZETTE/Presets` on macOS (the user
application-data folder on other systems), with favourites in `favourites.txt` next to them. The name of the loaded
preset is kept in the plugin state, so a session reopens showing it.

## Build

You need CMake 3.22 or newer, a C++17 compiler, and a JUCE 7.0.8 checkout.

```
git clone https://github.com/SCHMERZPUNKT/SCHMERZETTE.git
cd SCHMERZETTE
cmake -S . -B build -DJUCE_DIR=$HOME/Code/JUCE-7.0.8
cmake --build build --config Release
```

`JUCE_DIR` is the folder that contains `modules/`. The plugin is written to
`build/SCHMERZETTE_artefacts/VST3/SCHMERZETTE.vst3`. `-DSCHMERZETTE_AU=ON` also builds an Audio Unit.

JUCE 7.0.8 does not compile against recent macOS SDKs as it stands: `CGWindowListCreateImage` was removed, and
`modules/juce_gui_basics/native/juce_Windowing_mac.mm` needs a one-line patch (guard or remove the call that uses it).
This repository does not include JUCE or the patch.

## Tests

Pure DSP tests need only a compiler:

```
for t in Curves Downsample Dropouts EqPresets LimiterMath PathChoice PresetWiring Shapers WhiteNoiseMath WobbleMath; do
  clang++ -std=c++17 -Wall -Wextra -Werror -I Source Tests/${t}Test.cpp -o /tmp/$t && /tmp/$t
done
```

The JUCE tests are built with `cmake -S . -B build -DSCHMERZETTE_JUCE_TESTS=ON`, then building the `Schmerz*Test` targets:

| Target | What it checks |
|---|---|
| `SchmerzPresetStoreTest` | Saving and loading presets, favourites, bypass handling, the preset name surviving a state round trip |
| `SchmerzEditorTest <out.png> [<screenshot.png>]` | Builds the editor, checks there is one control per parameter, drives knobs, keys and selectors, renders the editor at full and half size. With a second path it also writes the clean screenshot used at the top of this README (`docs/editor.png`) |
| `SchmerzHostSmokeTest <path to SCHMERZETTE.vst3>` | Loads the built plugin like a host: 26 parameters, a bypass parameter, audio processes, bypass passes audio through exactly, state round trip |
| `SchmerzStateRoundTripTest` | The state block format |

## Releasing

The version lives in one place: the `project (SCHMERZETTE VERSION x.y.z)` line in `CMakeLists.txt`. The plugin bundle, the
version the host shows and the host smoke test all follow it. To release:

1. Bump the version in `CMakeLists.txt`. Use Semantic Versioning; while the version is 0.x, bump the minor number for
   anything that changes a parameter ID, range or the state or preset format (old sessions and presets may not load),
   and the patch number for fixes.
2. Move the entries under *Unreleased* in `CHANGELOG.md` into a new dated section, and update the links at the bottom.
3. Rebuild and run the tests (`SchmerzHostSmokeTest` fails if the built plugin's version differs from `CMakeLists.txt`).
4. Commit, then `git tag -a vX.Y.Z -m "SCHMERZETTE X.Y.Z"` and `git push origin main vX.Y.Z`.
5. `gh release create vX.Y.Z --title "SCHMERZETTE X.Y.Z" --notes-file <the changelog section>` (add `--prerelease` while 0.x).

## Source layout

```
Source/
  Parameters.h        parameter IDs, ranges and defaults
  processor/          the AudioProcessor: bypass, VU levels, state save and restore
  managers/           SignalChain: builds the chain shown above
  engine/             chain machinery: effects chains, dry/wet and path-choice groups, services, state block
  effects/            the effects: gain, wobble, distortion, dropouts, noise, quality, EQ, mono, limiter (and their math headers)
  eq/                 the four EQ curves
  distortion/         the five distortion shapers
  presets/            PresetStore
  gui/                the editor: Skin (layout and drawing), Widgets, PresetBar, SchmerzEditor
Resources/            fonts and the editor's images
Tests/                see above
CHANGELOG.md          what changed in each version
```

The editor is laid out on a fixed 1440 x 740 canvas in `Skin.h` (a 56 px preset bar above a 1440 x 684 deck) and scaled as a
whole. The deck is a rendered picture, `Resources/Images/scene.jpg`, at twice the design size. The code draws only what
moves: knob pointers, pressed keys (`keys_down.jpg` and `keys_up.jpg` are the same render with every key pressed, and a
pressed key swaps in its piece of them), the reels (12 x 12 sprite sheets of 144 frames), VU needles and the printed words.

## Credits and licences

- SCHMERZETTE is free software under the [GNU Affero General Public License v3.0](LICENSE): you may use, study, change and
  share it, including builds, as long as what you distribute stays under the same licence with its source. This is also the
  licence JUCE is used under here.
- Built with [JUCE](https://juce.com) 7.0.8, which is licensed under AGPLv3 or a commercial licence. This repository does
  not include JUCE.
- Fonts: [Barlow](https://github.com/jpt/barlow) (preset bar) and
  [Schibsted Grotesk](https://github.com/schibsted/schibsted-grotesk) (labels), both under the SIL Open Font License 1.1;
  the licence texts are in `Resources/Fonts/`.
- The licence covers the files in this repository, the emblem and logotype images included. The SCHMERZPUNKT and SCHMERZETTE
  names remain SCHMERZPUNKT's: a modified version should not present itself as the original.

&copy; SCHMERZPUNKT &middot; [schmerz.pk](https://schmerz.pk)
