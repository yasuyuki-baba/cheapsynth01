# Release archives and installers

## Publishing a release

1. Match the CMake, config.h, Windows and macOS versions. Add
   `docs/release-notes-X.Y.Z.md` and merge the tested revision to `main`.
2. Complete and record [runtime checks](iPlug2-migration-plan.md#remaining-runtime-checks).
   Check an upgrade and a clean install including **Customize**, DAW scanning
   and removal. Verify the signing environment below before tagging.
3. Push `vX.Y.Z` at that revision. CI builds the platform ZIPs, Windows Setup
   and a test DMG, and verifies an offline rebuild from the source ZIP.
4. **Publish release packages** checks the successful CI run, exact tag and
   ancestry on main. It rebuilds macOS from that commit, signs and notarizes it,
   checks the signed artifact hashes and verifies all ZIP manifests. Publication
   requires the signed DMG and macOS ZIP, Windows setup EXE, Windows, Linux and
   source ZIPs, and SHA256SUMS.txt. The Windows artifacts are unsigned.
5. If signing fails, fix the environment and dispatch **Publish release packages**
   from main with the successful tag CI run ID while its artifacts are retained
   (five days). Verify that the tag still points to the intended commit.

## Rehearsing a release

Push `vX.Y.Z-signing-test` on a main commit matching version X.Y.Z and its
release notes. This is a public Git tag. CI signs the same version as a normal
release. The publisher downloads and verifies the packages and checksums,
then skips GitHub Release creation. A separate disposable Mac verifies the
stapled ticket, installs all four products, verifies access as a regular user and runs auval.
To load all three formats in REAPER 7.86, manually dispatch the publisher
with the test tag's CI run ID and select `check_reaper` only if you agree to
the REAPER license for that run. The test provisions the bundled ReWire
support on a fresh runner and declines audio device setup. It checks discovery,
instantiation and parameter availability without testing playback.
The Mac has read access and receives no signing secrets.
Inspect both jobs in **Publish release packages**. A successful package check
alone does not establish host compatibility.

## Apple credentials and preview

On the Mac holding the certificate backup, authenticate GitHub CLI with
environment administration and secret write access. Run the following command
with the actual backup path and team ID. It creates the
[macos-signing environment](https://github.com/yasuyuki-baba/cheapsynth01/settings/environments)
if missing, checks its branch policy, uploads the backup and prompts for the
remaining secrets. It can also rotate credentials. For manual setup, select
**Selected branches and tags**, allow only the **main branch**, and enter the
values below in that environment.

```sh
bash scripts/setup-macos-signing.sh /path/to/DeveloperID.p12 TEAMID1234
```

| Kind | Name | Value |
| --- | --- | --- |
| Variable | `APPLE_TEAM_ID` | Ten-character Apple developer team ID |
| Secret | `APPLE_SIGNING_P12_BASE64` | Base64 of a password-protected PKCS#12 export with Developer ID Application and Developer ID Installer certificates and both private keys |
| Secret | `APPLE_SIGNING_P12_PASSWORD` | Export password |
| Secret | `APPLE_NOTARY_EMAIL` | Apple account email |
| Secret | `APPLE_NOTARY_PASSWORD` | Dedicated Apple app-specific password |

Run **macOS signing and notarization candidate** from main. It checks for arm64-only
binaries, signs nested code and all four products in a temporary keychain,
signs the distribution PKG and DMG, requires Apple's Accepted response and
validates the stapled DMG. The ZIP contains the signed products. Only the DMG
receives a ticket. Enable `upload_preview` to share both artifacts with anyone
who can read the repository for three days. Preview runs do not publish releases.

## Building installers locally

Create the verified platform ZIP below first. On Windows x64 install Inno Setup 6
(CI pins 6.7.4). On Apple Silicon use Xcode. Run the
matching command on each platform.

```sh
python scripts/native_installers.py --platform windows
python scripts/native_installers.py --platform macos
```

Both read the ZIP from `release-packages/` and write the installer there.
Local builds default to unsigned. For local Windows signing, sign the native
products before creating the ZIP with
`python scripts/sign_products.py --platform Windows --output build-native/out --identity THUMBPRINT --execute`.
After building Setup, use `signtool sign /sha1 THUMBPRINT /fd SHA256 /tr https://timestamp.digicert.com /td SHA256 release-packages/CheapSynth01-windows-setup.exe`
and verify with `signtool verify /pa /all release-packages/CheapSynth01-windows-setup.exe`.

## Creating and verifying archives

`scripts/release_package.py` packages built artifacts without installing or loading
plugins. Native products support Windows (APP/VST3/CLAP) and macOS
(APP/VST3/AUv2/CLAP), plus experimental Linux (APP/VST3/CLAP). The iPlug2
submodule and fetched SDK/dependency sources must match their recorded commits. Commit tracked project changes before packaging.
The setup script's restored SDK placeholder notices are verified against iPlug2.

```
python scripts/release_package.py create --build build-native --platform Windows --output release-packages/cheapsynth01-Windows.zip
python scripts/release_package.py create --build build-native --platform macOS --output release-packages/cheapsynth01-macOS.zip
python scripts/release_package.py create --build build-native --platform Linux --output release-packages/cheapsynth01-Linux.zip
python scripts/release_package.py create --build build-native --platform source --output release-packages/cheapsynth01-source.zip
python scripts/release_package.py verify --commit FULL_COMMIT_SHA --version 0.5.3 --platform source release-packages/cheapsynth01-source.zip
```

Each archive contains the project license, dependency notices and BUILD-INFO.json.
The manifest lists every payload file's SHA-256 and Unix mode, including symlink
content. It also records product/platform/version, full project revision and
SDK/dependency commits. Archives reject duplicate/unlisted/missing files, unsafe
paths, escaping symlinks, modified file modes and mismatched release identity.
Hashes detect corruption; they are not signatures. Signing/notarization is not
performed by this packager. See [host validation results](iPlug2-migration-plan.md).

The source ZIP includes tracked project files, iPlug2 and its fetched plugin SDKs,
TinyXML2 and test-only Google Test. Git metadata and build products are excluded.
Configure the extracted source without running the SDK setup script:

```
cmake -S . -B build-offline -DBUILD_PLUGINS=OFF -DBUILD_VST3_BOUNDARY_TESTS=ON -DCMAKE_BUILD_TYPE=Release -DFETCHCONTENT_FULLY_DISCONNECTED=ON -DFETCHCONTENT_SOURCE_DIR_TINYXML2="$PWD/dependencies/tinyxml2" -DFETCHCONTENT_SOURCE_DIR_GOOGLETEST="$PWD/dependencies/googletest"
cmake --build build-offline --parallel 2
ctest --test-dir build-offline --output-on-failure
```

For native compilation on Windows/macOS/Linux, use BUILD_PLUGINS=ON and the corresponding
platform generator. CI independently rebuilds/tests the extracted core and SDK
interface tests with FetchContent disconnected, verifies native archives, and
checks every release ZIP against the tag version and checkout SHA before producing
SHA256SUMS.txt. Archive checks run on ordinary branch/PR builds as well as tags.

Linux CI runs on Ubuntu 24.04 x86_64, installing the X11, GTK3, OpenGL and audio
development packages listed in CONTRIBUTING.md. Xvfb and Mesa software rendering
allow the keyboard-focus and APP startup tests to run without a physical display.
CI keeps test results, native binaries and verified packages from branch and
pull request builds for three days. Tag builds keep the native and source
packages for five days so publication can be retried. Linux archives include
the standalone executable, flat CLAP binary, VST3 bundle and their adjacent resource
directories. Keep those resource directories beside the corresponding binaries
when installing, and preserve the standalone executable bit when extracting the ZIP.
This CI does not establish physical audio/MIDI or real DAW compatibility.

Windows Git text attributes can report the restored CLAP SDK placeholder notices
as modified. Only the named SDK README/readme placeholders may differ in LF/CRLF
representation, and their complete text must still match iPlug2's fixed Git blob.
Other SDK modifications continue to block packaging.
