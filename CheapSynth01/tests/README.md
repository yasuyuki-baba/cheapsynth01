# Regression tests

The active Google Test suite exercises the framework-independent C++ core.
Portable tests run on Windows, macOS and Linux; no audio device is required.

```sh
cmake -S . -B build-core -DBUILD_PLUGINS=OFF -DBUILD_TESTING=ON
cmake --build build-core --config Debug --parallel 2
ctest --test-dir build-core -C Debug --output-on-failure
```

`./run_tests.sh` performs these steps and writes a JUnit report.
Use `./run_tests.sh --group presets` (also `audio`, `dsp`, `core`, `numerical`,
`midi`, `integration`, `observation`) to select a CTest label. Native UI tests
remain pending; `--group ui` reports this explicitly rather than passing an empty
suite. Run `ctest --test-dir build-core -C Debug -L regression` for correctness
assertions and `-L observation` for characterization cases. Pass ordinary Google Test arguments to
select cases, e.g. `./run_tests.sh --gtest_filter='StateTest.*'`.

Coverage includes MIDI note priority, controller reset and panic, 14-bit CCs,
source switching during held/releasing notes, event offsets and block partition
independence, re-preparation, sample-rate/filter/waveform safety, allocation-free
core rendering, FIR delay/gain/rejection, XML factory/user/session state and
truncated XML rejection. Two independent filter model suites check numerical behavior.

Native editor interaction, DAW automation, plugin scanning, AU validation and
host latency compensation still need testing on Windows/macOS.

## Output FIR benchmark

Configure a Release core build and build the optional benchmark target:

```sh
cmake -S . -B build-perf -DCMAKE_BUILD_TYPE=Release -DBUILD_PLUGINS=OFF -DBUILD_TESTING=OFF
cmake --build build-perf --config Release --target CheapSynth01FirBenchmark
./build-perf/CheapSynth01/core/CheapSynth01FirBenchmark
```

The executable reports median and p99 render times for 64-sample blocks at
48 kHz, plus a checksum of the rendered samples. It compares the scalar FIR
with the available SSE2, AVX2, and AArch64 NEON kernels at 4x and 16x. Oversampling OFF
provides a no-FIR timing reference. The cases cover idle, both filters, maximum
Modern resonance, cutoff modulation, all waveforms, noise, and block-boundary
edits to cutoff, resonance, volume, and pitch with note-on and note-off. The
benchmark runs the DSP core directly, so use a native host to measure complete
audio callbacks.

Products select AVX2 when supported by both the CPU and OS, SSE2 on other
x86-64 systems, and NEON on AArch64 targets with Advanced SIMD. Other targets
use the scalar FIR. The benchmark and tests can exercise individual kernels.
SIMD kernels sum taps in four lanes using double precision. The different
addition order can change the last bit of a rendered float sample relative to
the scalar kernel.

Use CMake's `-DCMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE=ON` to compare Release
builds with link-time optimization on a toolchain that supports it.

## Current coverage

Use CTest discovery for the current case count. Native product builds additionally
exercise VST3 boundary and parameter-presentation cases against SDK types.
See the
[native validation status](../../docs/iPlug2-migration-plan.md) for remaining host,
editor and device checks.

`unit/EnvelopeContinuityTest.cpp` exercises residual EG trajectories, live timing,
free-running source continuity and release/source switching. Preset assertions
cover same-name overwrite, failed replacement and missing-selected-file fallback.
`unit/PluginIdentityTest.cpp` guards plugin IDs and parameter index order.

Host-selection core assertions cover latest-valid requests, repeated selection,
cached user sound, malformed request chunks, pending-session identity, held-note
output equivalence, concurrent panel refresh and instance isolation. The request
and boundary-apply allocation probe runs 4096 pairs. This does not instrument
SDK callbacks or prove native host/UI thread safety. Whole-patch publication
now has concurrent regression assertions in `unit/PatchPublicationTest.cpp`.

Native product builds also run eight `vst3-boundary` tests against real SDK
interface types using simulated queues/streams. They do not load a plugin binary
or open an editor/device. Core-only builds remain independent of the SDK; use
`-DBUILD_VST3_BOUNDARY_TESTS=ON` to opt in with prepared SDK headers.


`unit/KeyboardInputTest.cpp` and the allocation probe cover UI/external note
ownership, per-instance PC input and cleanup. `unit/DspRegressionTest.cpp` adds
LFO/filter/noise/pitch regressions and independent empirical-stage arithmetic
references. Four NumericalRecoveryTest regressions cover VCA/filter nonfinite
input recovery, modulation fallback and usable smoothing after rejected controls.
MidiQueue cases guard stable clamping, future-event carry and empty
callback boundary processing. Native callback behavior requires verification in actual products.

## Linux standalone startup

Linux native builds with `xvfb-run` register `CheapSynth01.LinuxStartup` with
the `startup`, `linux`, `integration` and `regression` labels.
`unit/LinuxStartupTest.cpp` launches the actual APP in isolated temporary HOME
and XDG directories. Its 16 cases check first-run ancestor creation and private
permissions, existing permissions, configuration-path fallback, settings
restoration after reopening, explicit failure exits, INI write/flush/rename
errors and invalid audio-driver handling. Successful startup/close cases use
`--no-io`; error cases also exercise startup without that flag. No physical
audio/MIDI device is needed. Permission-denial cases require an unprivileged
user and are explicitly skipped when running as root.

This is one CTest entry wrapping 16 Google Test cases; it complements the
separate Xvfb keyboard-focus entry. Both require the patched experimental SDK
described in [the Linux build guide](../../CONTRIBUTING.md#linux-experimental).
They do not verify DAW hosting, physical device I/O or general editor interaction.

## Archive checks

Archive contract tests run independently, without loading a product:

```sh
python -m unittest discover -s CheapSynth01/tests/packaging -v
```

Fifteen independently constructed fixtures check file hashes, exact payload
coverage, required content, release identity, modes, safe ZIP/symlink paths and
opt-in signing command preparation.
Native compilation and source-archive offline rebuild run in CI. Actual plugin
loading, DAW/device and interactive UI verification are deferred.

`unit/MidiBehaviorTest.cpp` uses an independent
recording generator, a std::set oracle for all 128 keys and actual core audio for
velocity invariance across all waveforms. It covers every controller's production
range and fine/coarse pair, CC121 patch preservation, CC120/123 and held EG gates.
Mixed CC2/34 and Channel Pressure cases cover both event orders, source release,
LSB-only updates and CC121 cache clearing. CC64 tests cover the 63/64 threshold,
pedal-retained highest-note priority, repeated keys, return to physically held
keys, CC123 under sustain and CC121/CC120/prepare cleanup.
All 128 values of each removed panel CC guard unchanged patch/performance state
and absence of MIDI parameter publication. Direct MIDI mappings are limited to
performance inputs; UI/host automation retains all sound-design parameters.
Additional EG continuity regressions retain live attack bounds, residual release
targets after edits, sustain retrigger behavior and lifecycle observation reset.
Native listener/thread/teardown behavior requires actual iPlug2 runtime checks.

`unit/VcoBehaviorTest.cpp` retains glissando timing against an independent pitch
schedule, PWM periods from carrier-cycle means, live held-wheel range changes,
measured bend/fine-pitch/LFO offsets and empirical decay-per-second constants.
Source tests check held and released tone/noise transitions and exact remaining
release time, including unmatched key release and new-note recovery.
Live waveform/Feet choices preserve held note identity and finite nonzero audio.
Upstream sources intentionally run continuously; engine/VCA-gate silence is
separate from source note-state inactivity.

`unit/PresetBehaviorTest.cpp` checks all 18 embedded factory controls against
resource XML after perturbation, independent manual-panel readings, all 39 audible
factory sounds, user-file/session exclusions and sorted catalogue identity.
Percussion checks cover held-note decay and the longer open-hi-hat tail; sequence
checks render an eight-step sixteenth-note pattern and verify retriggering and silence.
Breath Lead checks cover audible output at zero breath and response to a live CC2
change during a held note.
Selection and rename preserve edited sound without reloading the preset file.
Seven filter-model regressions check numerical behavior, with three separate observations.
Observations characterize this build and are not native-host performance gates.

## Signal-path and timeline checks

`unit/SignalPathTest.cpp` includes historical Original DC/Modern response comparisons,
current filter reset/wrapper checks, VCA analytical
transfer/precision, Original modulation independence, FIR folded-bin controls and
settled response observations. `unit/EngineTimelineTest.cpp` checks explicit
connected routes, source/release/glissando timelines, MIDI boundaries/overflow,
breath endpoints and concurrent choice publication. Core allocation probes now
count C++ allocations and frees on first/variable/dense queue+engine+UI-bridge
processing; they do not intercept arbitrary SDK malloc or locks.

VCF depth assertions exercise the shared production cutoff ramp's duration,
linear slope in both directions, mid-ramp retargeting and preparation at host and
oversampled rates. Fixed spectrum constants are separate from the amended
`BehavioralBeforeRefactor` arithmetic oracle; see the stimulus, tolerances and
baseline-update policy in [DSP design](../../docs/DSP-design.md).
Known-signal controls validate DC/RMS/harmonic measurements. The extended
observation prints raw-filter folded-bin probes, not total alias power.
The provisional Modern replacement additionally checks an independent
four-integrator polynomial using the bilinear frequency substitution across
44.1/48/192 kHz, linear resonance/DC loss, and post-modulation recovery through
768 kHz. Original's provisional replacement checks an independent unit-DC
two-pole transfer at 44.1/48/192 kHz, monotonic Low / moderate High, equal DC
gain, exact panel threshold selection and driven modulation/reset/decay through
768 kHz. Both filters' fixed spectrum values were intentionally revised for
these sound changes; the historical arithmetic fixtures are unchanged.
Queue/engine tests compare pedal-retained audio against physically held audio,
then compare pedal-off/CC121 at an in-block offset against an ordinary Note Off,
including both filter models, tone/noise and 44.1/48/96 kHz. Mixed breath inputs
also preserve actual VCF/VCA audio routes.
Removed panel CCs at in-block offsets leave rendered audio identical to a
reference without those messages, including both filter models and tone/noise.

Old Decay XML files and host-session payloads cover schema-less and schema-1
values, migration to 8.58 ms, unchanged in-range values, re-save/reload and
atomic rejection of invalid data. Core and native IParam assertions quantify
the normalized automation mapping shift. These simulated host boundaries are
not a substitute for reopening projects and testing pedal input in an actual DAW.

`unit/ToneMeasurementTest.cpp` retains known-signal controls and production/strategy
spectrum/onset measurements. `unit/OnsetObservationTest.cpp` always renders and
checks repeated notes/stage transients. Set `CHEAPSYNTH_ONSET_OUTPUT` to an output
directory to export five mono PCM24 WAVs (48kHz) and five stage CSVs; filenames
start with `iplug2-`. For example:

```sh
CHEAPSYNTH_ONSET_OUTPUT=/tmp/cheapsynth-onsets ./run_tests.sh --gtest_filter='OnsetObservationTest.*'
python -m unittest discover -s CheapSynth01/tests/research -v
```

Research checks retain four conditional circuit equation cases; the three C++ RC
cases have the `research` CTest label. These hypothetical networks do not establish
production envelope calibration or operating-region validity.
