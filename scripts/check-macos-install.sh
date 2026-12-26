#!/usr/bin/env bash
# Installs into system folders on a disposable GitHub-hosted Mac only.
set -euo pipefail
[[ "$RUNNER_ENVIRONMENT" == github-hosted && "$RUNNER_OS" == macOS ]]
[[ "$DMG_SHA256" =~ ^[0-9a-f]{64}$ ]]
dmg=$1
printf '%s  %s\n' "$DMG_SHA256" "$dmg" | shasum -a 256 -c -
sw_vers
[[ "$(uname -m)" == arm64 ]]
work=$(mktemp -d "$RUNNER_TEMP/cheap-install.XXXXXX")
mount="$work/volume"
mkdir "$mount"
xcrun stapler validate "$dmg"
codesign --verify --strict --verbose=2 "$dmg"
hdiutil attach -readonly -nobrowse -mountpoint "$mount" "$dmg"
trap 'hdiutil detach "$mount"' EXIT
pkg="$mount/CheapSynth01.pkg"
pkgutil --check-signature "$pkg"
installer -showChoiceChangesXML -pkg "$pkg" -target / > "$work/choices.plist"
python3 - "$work/choices.plist" "$work/select.plist" <<'PY'
import plistlib
import sys
from pathlib import Path

choices = plistlib.loads(Path(sys.argv[1]).read_bytes())
ids = {item['choiceIdentifier'] for item in choices}
assert {'app', 'component', 'clap', 'vst3'} <= ids, ids
Path(sys.argv[2]).write_bytes(plistlib.dumps([
    dict(choiceIdentifier='app', choiceAttribute='selected', attributeSetting=1)
]))
PY
sudo installer -pkg "$pkg" -target / -applyChoiceChangesXML "$work/select.plist"
plugins=/Library/Audio/Plug-Ins
for bundle in /Applications/CheapSynth01.app "$plugins/VST3/CheapSynth01.vst3" \
  "$plugins/CLAP/CheapSynth01.clap" "$plugins/Components/CheapSynth01.component"; do
  test -x "$bundle/Contents/MacOS/CheapSynth01"
  codesign --verify --deep --strict --verbose=2 "$bundle"
  [[ "$(lipo -archs "$bundle/Contents/MacOS/CheapSynth01")" == arm64 ]]
done
hdiutil detach "$mount"
trap - EXIT

# Refresh the AU registry in this fresh runner account.
killall -u "$USER" AudioComponentRegistrar 2>/dev/null || true
for ((attempt=0; attempt<15; attempt++)); do
  auval -a > "$work/units"
  if grep -E '^aumu[[:space:]]+CS01[[:space:]]+BABA' "$work/units"; then break; fi
  sleep 2
done
auval -v aumu CS01 BABA

if [[ "${CHECK_REAPER:-false}" != true ]]; then
  echo "REAPER check requires explicit consent on a manual rehearsal."
  exit 0
fi

# REAPER 7.86 universal, hash from the Homebrew reaper cask.
curl -fsSL --retry 3 https://dlcf.reaper.fm/7.x/reaper786_universal.dmg -o "$work/reaper.dmg"
printf '%s  %s\n' 259f140eccd919b57d1faf5b2851a35ca077dd9993ca7cc5eb28d6d57b777866 "$work/reaper.dmg" | shasum -a 256 -c -
hdiutil attach -readonly -nobrowse -mountpoint "$mount" "$work/reaper.dmg" <<< Y
trap 'hdiutil detach "$mount"' EXIT
ditto "$mount/REAPER.app" "$work/REAPER.app"
hdiutil detach "$mount"
trap - EXIT

# Provision the bundled ReWire support before launch to avoid an interactive
# administrator prompt. Never change an existing installation or user profile.
config="$HOME/Library/Application Support/REAPER"
rewire="/Library/Application Support/Propellerhead Software/ReWire"
[[ ! -e "$config" && ! -e "$rewire" ]]
sudo install -d -m 755 -o "$USER" "$rewire"
for name in ReWire.bundle REAPERReWireDev.bundle; do
  ditto "$work/REAPER.app/Contents/Plugins/$name" "$rewire/$name"
done
ln -s "$work/REAPER.app/Contents/Plugins/REAPERReWireDev.bundle" "$rewire/REAPERReWireDev64.plugin"

mkdir -p "$config/Scripts"
cp "$PWD/scripts/check-reaper.lua" "$config/Scripts/__startup.lua"
printf '[REAPER]\nrewireslave=0\nuserewire=0\n' > "$config/reaper.ini"
export CHEAP_TEST_REPORT="$work/report"
"$work/REAPER.app/Contents/MacOS/REAPER" -newinst -nosplash -ignoreerrors &
host=$!
trap 'kill "$host" 2>/dev/null || true' EXIT
for ((attempt=0; attempt<120; attempt++)); do
  if [[ -f "$work/report" ]]; then
    cat "$work/report"
    grep -qx PASS "$work/report"
    exit
  fi
  kill -0 "$host" || break
  # Only decline device setup. Leave all other dialogs untouched.
  if ((attempt > 0 && attempt % 10 == 0)); then
    osascript <<'APPLESCRIPT'
tell application "System Events" to tell process "REAPER"
  if exists window 1 then
    if (value of static texts of window 1 as text) contains "Would you like to select your audio device driver now" then
      click button "No" of window 1
    end if
  end if
end tell
APPLESCRIPT
  fi
  sleep 1
done
echo "REAPER did not complete the plug-in check" >&2
exit 1
