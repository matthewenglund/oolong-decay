# Oolong Decay

A two-oscillator analog-style synth with a four-pole low-pass filter inspired by the SSM2040 design, mono/duo/poly voicing, a tempo-synced LFO with sample-and-hold, an 8-step sequencer, and a built-in effects chain. AU and VST3 instrument for Apple Silicon Macs (macOS 12+), built with JUCE 8.0.15.

## Sections

| Section | Controls |
|---|---|
| OSC 1 | Wave (Saw, Square, Pulse, Triangle), Octave (-2 to +2), Level, Pulse Width, Sub (-1 or -2 octaves square), Sub Level |
| OSC 2 | Wave, Octave, Semi (-12 to +12), Detune (cents), Level, Pulse Width, Sync (hard sync to osc 1), Cross Mod (osc 2 modulates osc 1 pitch at audio rate), Noise |
| FILTER | Cutoff, Resonance (self-oscillates near the top), Drive, Env Amount (+/-), Key Track |
| FILTER ENV / AMP ENV | Attack, Decay, Sustain, Release |
| LFO | Wave (Sine, Triangle, Saw, Square, S+H), Rate (Hz) or Sync + Division (1/1 to 1/16T), amounts to Pitch, Cutoff and PWM |
| VOICE | Mode, Voices (1 to 16, Poly only), Glide, Bend range, Velocity sensitivity, Volume |
| SEQUENCER | On/off, Division, Steps (1 to 8), Gate, and a transpose (-12 to +12) per step |
| Effects | Drive, Phaser, Chorus/Flanger, ping-pong Echo (tempo-synced), Reverb. Each is bypassed while its Mix is at 0% |

**Voice modes**
- **Mono:** one voice, last key wins, legato (envelopes only restart when no other key is held), glide between notes.
- **Duo:** one voice where osc 1 plays the lowest held key and osc 2 the highest, through a shared filter. Hold one key for a normal mono sound.
- **Poly:** up to 16 voices; when all are busy the oldest released voice is reused first.

**Sequencer:** hold a key (or chord) and each step transposes it by that step's amount and retriggers the envelopes. Steps follow the song position while the DAW plays and start from step 1 on the first key when stopped.

**MIDI:** notes with velocity, pitch bend, mod wheel (adds LFO vibrato), sustain pedal, all-notes-off. Every parameter (67) is automatable and can be MIDI-mapped from Live or Logic.

**Presets:** 16 factory presets in the Preset menu at the top (also listed as host programs). Saving your own sounds works through the DAW's preset save (Live: the device's save button; Logic: the plug-in header's Save As).

**Sliders:** most controls are horizontal sliders; the envelopes and sequencer steps are vertical faders. Drag from anywhere on a slider (it moves with the mouse, it doesn't jump to the click), Shift-drag for fine moves, double-click to reset to default, click the value to type one (`50%`, `1.2k`, `200 ms`), scroll wheel to nudge.

**Zoom:** Zoom menu (75% to 200%) or drag the bottom-right corner. The size is saved with the project.

## Install on the music Mac

**Installer (recommended):** copy `Oolong-Decay-<version>-mac-arm64.pkg` over and double-click it. It asks for your Mac password and installs:
- `Oolong Decay.component` (Logic and Live) to `/Library/Audio/Plug-Ins/Components/`
- `Oolong Decay.vst3` (Live) to `/Library/Audio/Plug-Ins/VST3/`

Click Customize on the Installation Type step to install only one format. The installer removes older hand-copied versions from `~/Library/Audio/Plug-Ins` so the synth does not show up twice.

The installer is not signed with an Apple Developer ID, so the first time macOS says it "cannot verify" it. Click Done, open System Settings > Privacy & Security, scroll down, and click **Open Anyway** next to the Oolong Decay message. Then open the installer again.

After installing: in Live, open Settings > Plug-Ins, turn on "Use Audio Units v2" and/or "Use VST3 Plug-In System Folders", then Rescan. It appears under Plug-ins > Matt Englund. Logic scans on launch; it appears under AU Instruments > Matt Englund. Try it first in a throwaway project.

**Manual (zip):** copy the `.component` to `~/Library/Audio/Plug-Ins/Components/` and the `.vst3` to `~/Library/Audio/Plug-Ins/VST3/`, then clear the download flag:
```
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"Oolong Decay.component" ~/Library/Audio/Plug-Ins/VST3/"Oolong Decay.vst3"
```

**Uninstall:** delete the two bundles from `/Library/Audio/Plug-Ins/Components/` and `/Library/Audio/Plug-Ins/VST3/`.

## Build

JUCE 8.0.15 is a git submodule. After cloning, fetch it with `git submodule update --init`.

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/StressTest_artefacts/Release/StressTest                 # stress test + CPU benchmark
./build/StressTest_artefacts/Release/StressTest --demo demos    # render every preset to WAV
./build/StressTest_artefacts/Release/StressTest --snapshot ui.png 1.0
installer/build_installer.sh                                   # builds dist/Oolong-Decay-<version>-mac-arm64.pkg
```

Only the Xcode command line tools are needed (no full Xcode). Requires `cmake` and `ninja` (Homebrew).

## Test results (2026-11-19, M4)

- Apple `auval`: AU VALIDATION SUCCEEDED (two harmless default-value rounding warnings)
- StressTest: random MIDI (notes, bend, mod wheel, sustain) with parameters randomized mid-note in all 3 voice modes, 3 sample rates x 5 block sizes (1 to 2048), no invalid output; all 16 presets load cleanly and make sound; save/restore round trip OK
- Pitch check: C3 measured 129.4 to 131.1 Hz across presets (130.8 expected)
- CPU per instance (48 kHz, 128-sample buffer): 0.15% mono sequence, 0.8% for an 8-note pad, 1.6% worst case (16 voices, every effect on)

## Known limits (v0.1)

- Hard sync and cross mod are not band-limited, so very high synced notes can alias.
- The filter is inspired by the SSM2040 topology (four poles, input saturation), not a circuit-level model.
- No in-plugin preset saving yet; use the DAW's preset save.

## License

Copyright (C) 2026 Matt Englund. Licensed under the GNU Affero General Public License v3.0 (see `LICENSE`). Built with [JUCE](https://juce.com), used under its AGPLv3 license.
