# Historical Linux validation

See the [current Linux build instructions](../CONTRIBUTING.md#linux-experimental) for setup.

The following runs predate the unified submodule setup and used external
checkouts or the former compatibility patch. They document their tested SDK
trees, not a fresh validation of the current application and setup on Linux.

Local validation used Ubuntu 24.04 ARM64, GCC 13.3, Xvfb and Mesa llvmpipe:
APP/VST3/CLAP builds, APP drawing, preset switching, fader changes, keyboard
expansion/collapse, PC-key highlighting, XML Save As, and normal exit/reopen.
The native suite has 255 CTest entries (including the Xvfb focus test); three
existing `SignalPathTest` numeric-reference comparisons fail on this setup:

- `BehavioralModelsMatchFrozenArithmeticIncludingSafetyExactly`
- `OriginalCombinedModulationMatchesIndependentSemitoneCutoff`
- `ModernWrapperMatchesFrozenCircuitArithmeticAndReset`

All three also fail on the unmodified CheapSynth01 commit
`8517b92aca28dccdd6aa3cc8ef7db12185403c5e` in the same ARM64 Release environment.
Do not suppress these failures or treat that ARM64 suite as fully passing.
That run did not validate real audio devices, DAW-hosted VST3/CLAP, x86_64, HiDPI
or native Wayland. Linux packages are not produced by the release workflow yet.

Additional validation on 2026-10-20 used commit `4aa40d0`, Ubuntu 24.04.4 x86_64
under WSL2/WSLg, GCC 13.3 and Release builds with the patched iPlug2 baseline above.
The VST3 SDK was `v3.8.0_build_66`; CLAP SDK and helpers used the revisions pinned
in `scripts/setup-iplug2.sh`. Mixing older CLAP headers with current helpers caused
compile errors; using the matching pinned revisions resolved them.

- Core suite: all 241 CTest entries passed.
- Native suite: all 255 entries passed, including the Xvfb keyboard-focus test,
  parameter presentation and VST3 SDK boundary cases. The three ARM64 numerical
  failures listed above did not reproduce in this x86_64 environment.
- APP, VST3 and CLAP built successfully, with no missing shared libraries.
  WSLg window creation was checked. Automated Xvfb smoke checks verified nonblank
  drawing, next-preset display changes, keyboard expansion/collapse (400/640
  pixels), PC-key press/release highlighting and normal exit/reopen, both with
  `--no-io` and with device I/O enabled.
- APP audio was captured from a dedicated PulseAudio null sink through the ALSA
  default device at 44.1 kHz, with a 512-frame application buffer. PC-key notes
  produced a captured peak of approximately 0.0662, with no nonfinite samples.
  This verifies the software audio path, not physical playback or latency.
- The actual VST3 binary loaded and exposed its factory/class metadata.
  A minimal local CLAP host loaded the actual binary, activated stereo processing
  at 48 kHz/256 frames, and verified initial silence, finite identical left/right
  output after MIDI note-on (peak approximately 0.2030), and silence after note-off.
  These are smoke checks, not DAW-hosted plugin/editor validation.

The initial validation also reproduced SIGSEGV (exit 139) when the configuration
parent did not exist: settings initialization failed, but APP startup continued
with no audio driver. The fixes now included in the pinned fork create missing
ancestors, check initialization, and reject uninitialized audio-device
access. Its SWELL INI writer propagates open, buffered-write, close and rename
errors instead of reporting successful saves; failed writes leave existing
settings intact and invalidate the in-memory cache.

The fix was verified with 16 executable-level Xvfb startup cases, registered as
one additional CTest entry (256 total native entries). They cover absent parents,
private/new versus preserved/existing permissions, unset/empty/relative XDG
paths, unavailable configuration bases, reopen/settings restoration, directory
and file-write failures, and invalid audio drivers. Successful startup cases use
`--no-io`; failure cases also exercise ordinary device-enabled startup. The
existing keyboard-focus test still passes. APP/VST3/CLAP builds and patch
application against the exact SDK baseline were also checked.

WSL2 also lacked `/dev/snd/seq`; APP logged ALSA
sequencer initialization errors but continued running with PC-keyboard audio.
Physical audio/MIDI devices, real DAW hosting, HiDPI and native Wayland remain
unverified.

Validation on 2026-10-22 with iPlug2 commit `d12749072` used Ubuntu 24.04.4
x86_64 and a Release build. Applying the regenerated patch to the baseline
reproduced that commit's complete tracked Git tree exactly. APP, VST3 and CLAP
built successfully against the local SDK checkout, and all 256 native CTest
entries passed, including the Xvfb startup and keyboard-focus regressions.
The iPlug2 Linux regression suite also passed all 56 entries, covering APP,
VST3/CLAP host lifecycle and failure paths, dialogs, clipboard, timers, SDK
detection, and COPY/SYMLINK deployment with resource isolation.

Additional smoke tests loaded the actual CheapSynth01 VST3 and CLAP products
into iPlug2's minimal test hosts: all eight VST3 modes and eleven CLAP modes
passed. The temporary host probes only adjusted editor-size detection for the
400-pixel-high synth UI and the VST3 gesture position to its LFO speed fader.
Checks included rendering, repeated editor open/close, native close/reopen,
VST3 parameter gestures, host-loop switching, callback fallbacks, and injected
initialization failures. These are Xvfb/software-rendering checks, not real DAW
validation. This run did not repeat audio capture or physical device testing.

Validation on 2026-10-31 updated the patch to iPlug2 commit `dad63b32`.
Applying it with `git apply --index` to a clean baseline checkout reproduced the
target commit's complete tracked Git tree exactly. Native validation used an
isolated patched checkout on Ubuntu 24.04.5 ARM64 with GCC 13.3 and Release builds.
APP, VST3 and CLAP built successfully; 278 of 281 CheapSynth01 CTest entries passed,
including the Xvfb startup and keyboard-focus tests. Three strict DSP arithmetic
comparisons in `SignalPathTest` failed and reproduced with `BUILD_PLUGINS=OFF`,
without any iPlug2 dependency; they are not caused by this SDK patch update.

All 50 selected iPlug2 Linux regressions passed, covering APP UI-thread dispatch
and callback teardown, VST3 lifecycle, REAPER embedding, scaled coordinates,
XIM/Compose input, XCB parent validation, dialogs, clipboard, timers, OSC polling
and WebView configuration rejection. The full SDK test build is blocked by the
upstream `Tests/Linux/WebView/FailedEditor.h` reference to `iplug::MakeConfig`;
CLAP host regressions depending on that fixture were excluded, and deployment
fixtures were not rerun. The patch retains the upstream tree without local fixes
for this test-only build error. Real DAW, live IME and physical device validation
remain pending.
