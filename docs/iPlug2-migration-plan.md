# Native validation status

CheapSynth01 ships standalone, VST3 and CLAP builds on Windows, macOS and
experimental Linux, plus AUv2 on macOS. Current macOS builds target Apple
Silicon only. The Intel results below describe the earlier universal build.

## Recorded checks

- On Windows x64 the [Release installer test](https://github.com/yasuyuki-baba/cheapsynth01/actions/runs/51879643836)
  installed all three formats, compared their SHA-256 hashes with the build
  outputs and checked removal with the uninstaller. Windows builds are unsigned.
- On macOS 15.8.3 Intel the [signing rehearsal](https://github.com/yasuyuki-baba/cheapsynth01/actions/runs/51887313975)
  built `v0.5.3-signing-test` (`d667809`) with the release workflow from
  `5166c45`. Apple accepted the signed DMG. A clean runner validated the
  stapled ticket and installed all four products from the signed PKG.
  A regular user could access each executable and verify its signature and
  both architectures (x86-64 and arm64). AUv2 passed `auval`.
  The publisher verified the six packages and skipped publication.
  REAPER initially stalled on first launch. A [repeat installation](https://github.com/yasuyuki-baba/cheapsynth01/actions/runs/51891851496)
  using the same signed DMG and a fresh REAPER 7.86 profile passed.
  REAPER discovered VST3, CLAP and AUv2, loaded each on a track and
  reported plug-in parameters. This check skipped audio device setup.
- On Linux x86-64 an instrumented 0.5.2 VST3 build played MIDI notes with
  cutoff automation in Ardour 8.12. The test captured audio from JACK's
  non-realtime dummy backend at 48 kHz. Physical audio devices and realtime
  scheduling remain untested.

## Current automated checks

- Portable DSP/state core: numerical references, routing, MIDI, envelope/source
  continuity, patch publication, preset behavior and allocation probes
- Native SDK interfaces: VST3 queues/state streams and iPlug2 parameter presentation
- Python tests: release archives, signing preparation and conditional hardware equations
- CI: formatting, Windows/macOS/Linux builds, installer checks and tagged offline source rebuilds

See [the test guide](../CheapSynth01/tests/README.md), [DSP design](DSP-design.md),
[host integration](iPlug2-host-integration.md) and
[release preparation](iPlug2-release-packaging.md) for scope and commands.

## Remaining runtime checks

- Scanning and loading in other hosts, automation, program selection and state restoration
- Native Apple Silicon execution and host compensation for the reported 16-sample FIR latency
- Editor controls, gestures, keyboard focus, resize, asynchronous dialogs and teardown
- Standalone audio/MIDI preferences, device switching and persistence after restart
- Complete SDK callback allocation/locking and native control thread behavior
- Upgrades from earlier manual installations, including duplicate plug-in detection

Record platform, product format, host/device versions, source revision and results
when performing these checks. Compilation and ZIP checks alone do not establish
runtime readiness.

## Product scope

Plugin identities, parameter index order, preset locations and XML preset support
are documented in [the architecture notes](iPlug2-migration.md).
Hardware research provenance remains documented under `docs/hardware/`.
