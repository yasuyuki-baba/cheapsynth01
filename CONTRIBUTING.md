# Development

CheapSynth01 uses C++20 and iPlug2. The audio engine is a separate static library;
it can be developed and tested without building a plugin.

## Core tests (Windows/macOS/Linux)

Requires CMake 3.25+, a C++20 compiler, and Git. CMake fetches the pinned TinyXML2
10.0.0 and Google Test 1.14.0 dependencies on first configuration.

```sh
cmake -S . -B build-core -DBUILD_PLUGINS=OFF -DCMAKE_BUILD_TYPE=Debug
cmake --build build-core --config Debug --parallel 2
ctest --test-dir build-core -C Debug --output-on-failure
```

## Desktop products

All native platforms use the same iPlug2 submodule from
[`yasuyuki-baba/iPlug2`](https://github.com/yasuyuki-baba/iPlug2), pinned to
`27d9d2295e298a28b2e48fcd04970c154410f364` from
[`integration2`](https://github.com/yasuyuki-baba/iPlug2/tree/integration2).
It includes upstream Linux support plus the AUv2 Cocoa host-resize notification
fix and its close-observer cleanup. CheapSynth01 continues
to use NanoVG/GL3 on Linux.
No compatibility patch or separate Linux checkout is required.
The commit is fixed by the parent repository, not a moving fork branch.

When upgrading from 0.5.3 or earlier, run the setup script below to populate
`modules/iPlug2/`. Git may leave the old `iPlug2/` directory in place. Check it
for local work before removing it. Use a fresh build directory or reconfigure
with `-DIPLUG2_DIR="$PWD/modules/iPlug2"` to replace the cached SDK path.

Initialize iPlug2 and its pinned plugin SDKs with Git Bash on Windows or bash
on macOS/Linux. Linux also needs the system prerequisites listed below.

```sh
bash scripts/setup-iplug2.sh
cmake -S . -B build-native -DCMAKE_BUILD_TYPE=Release -DBUILD_PLUGINS=ON -DIPLUG_DEPLOY_PLUGINS=OFF
cmake --build build-native --config Release --parallel 2
ctest --test-dir build-native -C Release --output-on-failure
```

Windows requires Visual Studio with C++ desktop tools and Windows SDK; macOS
native products require full Xcode, including `ibtool` for the APP menu resource.
The Command Line Tools alone are sufficient for core tests, not the APP build.
If the active developer directory points to Command Line Tools, set
`DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer` in the build environment
to select an installed Xcode without changing the system-wide selection.
The deployment target is macOS 10.15 or
newer because user preset/state paths use `std::filesystem`. Add `-DSTANDALONE_ONLY=ON` for an APP-only
build. `-DIPLUG2_UNIVERSAL=ON` builds Intel/Apple Silicon binaries on macOS.
Products go into `build-native/out`. Installation is disabled by default; set
`IPLUG_DEPLOY_PLUGINS=ON` only when you intend to install them.

Supported products are APP, VST3 and CLAP on Windows, macOS and Linux, plus
AUv2 on macOS. CI testing targets all three platforms. Switching to this fork also updates the
SDK on those platforms; revalidate all three platforms before treating the
shared SDK revision as release-ready.

The shared-submodule migration was checked on macOS on 2026-11-03: APP, VST3,
CLAP and AUv2 built with the pinned fork, all 274 regression-labelled CTest
entries passed, and all 15 release-archive/signing-preparation contract tests
passed. Repeated setup left the submodule clean at the same commit.
Windows and Linux have not been rerun for this migration; the Linux results
below are historical, not a substitute for that validation. Native DAW/device
and interactive editor checks remain separate.

## Linux (experimental)

The Linux presets use Ninja and default to Release. Core-only builds do not need
iPlug2 or a display:

```sh
cmake --preset linux-core
cmake --build --preset linux-core
ctest --preset linux-core
```

The shared pinned submodule provides the X11 backend. It includes
APP build and startup fixes, editor resizing, idle/host lifecycle synchronization,
clipboard and dialog handling, resource isolation, path validation, and Linux
regression tests. The pinned revision keeps APP and REAPER UI dispatch on the owning
main loop, defers callback-triggered teardown, adds scaled pointer coordinates and
XIM UTF-8/Compose input, and validates X11 parents through XCB. It also requires
explicit Linux OSC polling. Optional WebKitGTK WebView and Skia dependencies
are not required by the CheapSynth01 Linux presets.
The earlier compatibility patch has been removed in favor of the pinned fork.

For Ubuntu 24.04, install the native development prerequisites:

```sh
sudo apt-get install build-essential cmake ninja-build git curl pkg-config python3 \
  libfreetype-dev libfontconfig-dev libx11-dev libx11-xcb-dev libxcb1-dev libxi-dev libxext-dev \
  libxrender-dev libxrandr-dev libxfixes-dev libxcursor-dev libgl-dev \
  libgtk-3-dev libasound2-dev libjack-jackd2-dev libpulse-dev xvfb xauth
```

From the CheapSynth01 repository root, in bash:

```sh
bash scripts/setup-iplug2.sh
cmake --preset linux-native
cmake --build --preset linux-native
ctest --preset linux-native
```

The setup script synchronizes the submodule URL, checks out the pinned revision,
and fetches fixed VST3/CLAP SDK revisions. It rejects a populated plugin SDK at
a different revision rather than silently replacing it. When switching branches
with different submodule pins, rerun setup and use a clean build directory.

Products are written to `build-linux-native/out`, with deployment disabled. The
`linux-standalone` configure/build/test presets build APP only. `Xvfb` and `xauth` enable the X11
keyboard-focus and standalone-startup regression tests; without `xvfb-run` those
tests are not registered. The startup test builds and launches the actual APP.
GTK3 is an iPlug2/SWELL dependency; the synth does not call GTK directly.

Launch `build-linux-native/out/CheapSynth01` in an X11 desktop session for audio
and MIDI device setup. Adding `--no-io` disables audio/MIDI device I/O and is
useful for GUI-only smoke tests; it does not verify audio output. Keep the
accompanying resources directory with the executable/plugin products. User
audio/MIDI settings use `$XDG_CONFIG_HOME/cheapsynth01/settings.ini`, falling back
to `$HOME/.config/cheapsynth01/settings.ini` if `XDG_CONFIG_HOME` is unset, empty
or relative. Missing ancestors are created with private permissions (0700,
subject to the process umask); existing directory permissions are preserved.
An absolute configuration base is required. Directory or settings-write failures
are reported to stderr and terminate startup with exit code 1, before audio or
editor initialization. Audio-device selection failures after successful host
initialization retain the SDK's existing settings-recovery behavior. User
presets use `$XDG_DATA_HOME/CheapSynth01/UserPresets`, falling back to
`~/.local/share/CheapSynth01/UserPresets` if `XDG_DATA_HOME` is unset, empty or
relative.

[Historical Linux validation](docs/Linux-validation-history.md) records the
SDK revisions, test environments and results from earlier builds.

## Standalone audio and MIDI settings

The APP product uses iPlug2's built-in Preferences dialog. Open
`File > Preferences…` (`Ctrl+,`) on Windows or `CheapSynth01 > Preferences…`
(`Cmd+,`) on macOS. Select the audio output device/channels, sample rate, buffer
size and MIDI input device/channel there. The host saves settings to its
`settings.ini` and restores them on the next launch. These settings belong to
the standalone host; plugin formats use their DAW's device settings.

The macOS SWELL dialog/menu definitions in `CheapSynth01/resources/main.rc_mac_*` are generated
from the shared Windows resource script. Regenerate them after changing dialogs
or menu commands:

```sh
perl modules/iPlug2/WDL/swell/swell_resgen.pl CheapSynth01/resources/main.rc
```

Read [the architecture notes](docs/iPlug2-migration.md) for implementation details.
Keep runtime DSP free of allocations and GUI/file
operations. The engine processes mono internally and duplicates its final output
for stereo. Parameter indices in `CheapSynth01/core/Parameters.h` are permanent host IDs;
append future parameters, do not reorder existing ones.

Native validation includes opening the editor, all MIDI controls, XML import and
user preset CRUD, host automation/state save and restore, plugin scanning,
`auval -v aumu CS01 BABA` on macOS, and latency compensation in a real DAW.

## Out-of-source project layout

The build follows iPlug2OOS: a thin root entry includes the pinned `modules/iPlug2/`
submodule and adds `CheapSynth01/`, whose `CMakeLists.txt` calls
`iplug_add_plugin` with an explicit desktop format list. `CheapSynth01/config.h`
and `CheapSynth01/resources/` belong to the plugin; `CheapSynth01/core/` owns the
independent core target. Native IDE projects are generated by CMake rather than maintaining
additional copies of SDK/common IDE settings.

The product directory follows the official
[iPlug2OOS template](https://github.com/iPlug2/iPlug2OOS/tree/4c648f7636578e2bbeffde4c4bfe2359fa3b69d6/TemplateProject):
product CMake, `config.h`, implementation and `resources/` stay together.
`core/` and `tests/` inside the product directory are project-specific extensions;
the template does not prescribe a unit-test directory. Internal directory names
use lowercase, following the template's `resources/` and `scripts/` convention.
Core-only builds enter the same product directory and build its independent
target without initializing iPlug2.

The plugin class and its main source files use the product name, `CheapSynth01`,
following TemplateProject. UI implementation lives in `CheapSynth01_UI.cpp`.
The independent core uses `prepare(sampleRate)` and `reset()` for DSP lifecycle.
`setPitchBend(value)` accepts raw MIDI pitch bend (0..16383, center 8192);
`setPitchBendSemitones(value)` explicitly accepts a semitone offset.

```text
modules/iPlug2/          # Pinned SDK submodule
CheapSynth01/            # Product directory
  CMakeLists.txt
  config.h
  CheapSynth01.*
  CheapSynth01_UI.cpp
  ui/                    # IGraphics controls
  resources/             # Product and platform resources
  core/                  # Framework-independent DSP/state target
    dsp/
    cs01synth/
    interaction/         # Keyboard input and editor lifetime
    resources/presets/
  tests/                 # Core, SDK-interface and Python tests
```

Keep iPlug2-dependent code outside `CheapSynth01/core/`, including IGraphics controls in
`CheapSynth01/ui/`. `CheapSynth01/core/interaction/` contains framework-independent keyboard input
and editor-lifetime logic shared with the tests; it must not include iPlug2
headers. `CheapSynth01/core/resources/presets/` belongs to the core preset catalogue, while
`CheapSynth01/resources/` contains product and platform resources. Active tests
live in `CheapSynth01/tests/`.

With CMake 3.25+, use the platform presets, for example:

```sh
# macOS (universal native products, generated Xcode project)
cmake --preset mac-native
cmake --build --preset mac-native-release
ctest --preset mac-native-release
# Windows (generated Visual Studio 2022 x64 solution)
cmake --preset win-native
cmake --build --preset win-native-release
ctest --preset win-native-release
```

`mac-core`/`win-core` configure without the iPlug2 submodule; the
`mac-standalone`/`win-standalone` presets configure APP only. Both Debug and Release
build/test presets are available. Preset builds stay in separate `build-*`
directories and produce JUnit reports. Existing direct CMake commands remain valid.

### VS Code

Install the Microsoft C/C++ and CMake Tools extensions. Select a configure preset
with CMake Tools and configure the project; IntelliSense obtains the active
target's include paths and definitions from CMake Tools, including with Xcode and
Visual Studio generators that do not produce `compile_commands.json`.

To debug the standalone application, build `mac-native-debug` or
`win-native-debug`, then select the matching `iPlug2 standalone` launch
configuration. These configurations use the native presets' `build-*/out`
products. For standalone-only presets or a custom build directory, adjust the
launch configuration's `program` path to that build's output.

## AUv2 host resizing

The integration2 SDK forwards Cocoa parent/view size changes to the editor.
CheapSynth01 fits its current 1240 by 400 (compact) or 1240 by 640 (expanded)
canvas uniformly inside the host's dimensions, using the same 75–200% scale
limits as the display-scale menu and corner resizer. Host changes do not alter
the logical control coordinates or request another host resize. Other formats
retain their existing SDK host-resize handling. Reopening starts with the
keyboard/monitor hidden and preserves the display scale.

CI runs the fork's real Cocoa-view regression executable on macOS as well as
geometry policy unit tests. This does not replace testing the CheapSynth01 AU
in a real host: check parent resizing, display-scale changes, keyboard/monitor
open/close, editor close/reopen and Retina/non-Retina moves.

## Linux standalone settings preparation

The Linux standalone adds an application-owned preparation step before the SDK
main function. It validates the settings directory and audio-driver selection,
completes missing settings with Linux defaults and atomically saves them with
checked open/write/flush/close/rename operations. Complete values keep the SDK's
initial default-writing pass from needing to change them. Unknown sections and
comments are preserved, and a pre-existing temporary symlink is rejected.
This does not change SDK source or its later Preferences persistence behavior.
The SDK submodule remains exactly the integration2 commit listed above.
