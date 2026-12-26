# CheapSynth01

[**Download CheapSynth01**](https://github.com/yasuyuki-baba/cheapsynth01/releases/latest) · [**Listen to the 12-second demo**](docs/audio/factory-demo.mp3?raw=true) · [Installation](INSTALL.md) · [User guide](docs/User-guide.md)

CheapSynth01 is a free, open-source emulation of a compact monophonic
synth from the early 1980s. Play punchy bass lines and bright, sliding leads
in your DAW or as a standalone instrument.

![CheapSynth01 synthesizer panel](docs/images/cheapsynth01.png)

The [factory demo](docs/audio/factory-demo.mp3?raw=true) plays three of the 38 sounds in **MEMORY**.
Hear **Synth Bass** at 0:00, **Clavinet** at 0:04 and **Solo Synth Lead** at 0:08.
Each phrase uses the factory settings with level matching and no added effects.

## Download

| Download ZIP | DAW plug-ins included with the standalone app |
| --- | --- |
| [Windows](https://github.com/yasuyuki-baba/cheapsynth01/releases/latest/download/cheapsynth01-Windows.zip) | VST3, CLAP |
| [macOS](https://github.com/yasuyuki-baba/cheapsynth01/releases/latest/download/cheapsynth01-macOS.zip) | AUv2, VST3, CLAP |
| [Linux (experimental)](https://github.com/yasuyuki-baba/cheapsynth01/releases/latest/download/cheapsynth01-Linux.zip) | VST3, CLAP |

macOS builds after 0.5.3 require Apple Silicon and macOS 11 or later.

[What’s new in 0.5.3](docs/release-notes-0.5.3.md)

For releases with installers, choose the Windows setup EXE or macOS DMG on
[GitHub Releases](https://github.com/yasuyuki-baba/cheapsynth01/releases/latest).
For manual installation, extract the ZIP and open `out/`. See the
[installation guide](INSTALL.md) for format selection and DAW scanning. The Linux build targets Ubuntu 24.04 x86-64 with X11 and OpenGL.

## Play your first bass line

1. Open the standalone app and choose your audio output in **Preferences**.
   In a DAW, load CheapSynth01 on an instrument track and enable monitoring.
2. Click the preset name under **MEMORY** and choose **Synth Bass**.
3. Turn on **KEYBOARD + MONITOR**. Click the on-screen keys or, with the
   editor in focus, play `A` `S` `D` `F` on your computer keyboard.
   Use `Z` and `X` to change octaves. You can also play via MIDI.
4. For a longer bass tone, raise **Sustain**. Hold `A`, tap `F` and release
   it. The higher note takes priority, then the bass returns to `A`.
   Raise **GLISS.** to hear the pitch step between the two notes.

[No sound? Check the output, monitoring and breath controls.](docs/User-guide.md#if-there-is-no-sound)

## Shape the sound

- **Compare the filters.** Hold a note and sweep **Cutoff**. Filter **I**
  has a two-pole slope and a Low/High **RES** switch. Filter **II** has a
  steeper four-pole slope and continuous resonance.
- **Add movement.** Select **PWM** and adjust **PWM Speed**. The LFO stays
  free to modulate pitch or cutoff. For percussion, set **Feet** to **WN**
  for white noise and try a short decay with zero sustain.
- **Play with breath control.** Use a MIDI breath controller to open the
  filter, raise the volume or do both. See the [MIDI assignments](docs/MIDI-Implementation.md).
- **Save a variation.** Choose **Save** under **MEMORY** to store a user
  preset as XML. You can also import presets and recall sounds in DAW sessions.

Six of the [38 factory sounds](docs/Factory-presets.md) follow panel diagrams
from the original manual. Choose **Default** to start from the initial
settings. The filter models are experimental approximations. The
[DSP guide](docs/DSP-design.md) explains how they work and which hardware
characteristics still need measurement.

## Development

CheapSynth01 uses C++20 and iPlug2. The [synth engine](CheapSynth01/core)
runs independently of the [plug-in and editor](CheapSynth01). It defaults to
4× oversampling and reports 16 samples of latency at every oversampling setting.

- [Build from source](CONTRIBUTING.md) · [Run the tests](CheapSynth01/tests/README.md) · [CI results](https://github.com/yasuyuki-baba/cheapsynth01/actions/workflows/ci.yml)
- [Signal flow](docs/DSP-design.md#signal-path) · [Hardware research](docs/hardware/README.md) · [Documentation index](docs/README.md)

## License

CheapSynth01 is licensed under [GPLv3](LICENSE). See [third-party notices](THIRD_PARTY_NOTICES.md)
for the licenses of iPlug2, TinyXML2, Roboto and other dependencies.
