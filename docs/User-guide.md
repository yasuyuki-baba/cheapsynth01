# Using CheapSynth01

CheapSynth01 plays one note at a time. Launch the standalone application or load
VST3/CLAP (Windows, macOS or experimental Linux) or AUv2 (macOS) on an instrument track in your DAW.
For building the current products, see [CONTRIBUTING.md](../CONTRIBUTING.md).
See [tested hosts and platforms](iPlug2-migration-plan.md) for validation details.

## Audio and MIDI Setup

Plugins use the DAW's audio and MIDI configuration. In standalone, open
`File > Preferences…` (`Ctrl+,`) on Windows or `CheapSynth01 > Preferences…`
(`Cmd+,`) on macOS. The iPlug2 Preferences dialog selects the output device and
channels, sample rate, buffer size and MIDI input device/channel. Settings are
saved by the standalone host for the next launch.

All MIDI channels feed the same voice. When several notes are held, the highest
note sounds; overlapping notes retain the envelope gate. Releasing the highest
note returns to the highest remaining note. Velocity does not change volume.
The sustain pedal (CC64) retains released notes and their envelope gate. Highest-note
priority includes pedal-retained notes. Lifting the pedal returns to the highest
still-held key, or starts the normal release when no keys remain.
Stopping DAW transport alone does not stop
a held note. See [MIDI assignments and panic messages](MIDI-Implementation.md).

Direct MIDI control is limited to playing and performance expression. Change
sound-design parameters such as Cutoff, Resonance, EG times, waveform and filter
model using the UI or DAW automation. Use DAW-side mapping to assign external
knobs; panel parameters have no fixed CC assignments. The standalone application
uses the same MIDI scope and has no MIDI Learn.

## Keyboard and Controls

Enable **KEYBOARD + MONITOR** to display the keyboard, output scope and
output meter. The meter shows RMS level and a peak held for 500 ms; a red peak
indicates output above 0 dBFS. It measures the final mono signal sent to the
outputs, which is duplicated when stereo output is selected. Click the
keys or play with the PC keys `A W S E D F T G Y H U J K O L`, starting at MIDI note
48. `Z` lowers the PC-keyboard octave and `X` raises it. PC playing requires the
editor to have focus and pauses during text entry. Hiding the keyboard, changing
its octave or leaving the editor releases the relevant UI notes while retaining
externally held MIDI notes.

Sliders and knobs use standard iPlug2 interactions: drag or scroll to adjust,
Shift/Ctrl for fine adjustment, click the displayed value to type, and double-click
the control to reset. A temporary bubble shows the value and unit during slider
and knob adjustment. Pitch bend range number boxes support typed editing.
Filter tabs **I** and **II** select Original and Modern; both use the label **RES**.

Modern uses a provisional four-integrator, multi-feedback model with continuous
resonance. Its stable range preserves low-frequency gain. Above about 97%
resonance it can sustain a tone without oscillator input; lowering resonance
lets it decay. The onset and amplitude are musical approximations. At low
resonance, its rolloff is aligned with Original Low for easier comparison at
the same Cutoff setting; its high-frequency slope remains steeper. These are
musical approximations, not measured hardware behavior. Existing Modern presets
and saved sessions sound different at the same parameter values.

Original now also uses a provisional replacement: Low is non-resonant, while
High has a moderate resonance peak. Additional lowpass-state feedback has been
removed, so both settings have the same small-signal DC gain before input
limiting. Existing Original presets and saved sessions can change in level,
timbre and peak frequency. There is no automatic volume/cutoff compensation or
legacy mode; saved parameter values and preset files are unchanged. Cutoff sets
the two-pole natural-frequency scale, not the High peak frequency. Both filter
replacements are experimental sound choices, not verified hardware calibration.

The defaults below are parameter initialization values. **Default** restores the
initial sound controls; factory sounds and saved sessions can set other values.
Depths and levels use normalized values from 0 to 1.

| Control | Range or choices | Default | Effect |
| --- | --- | --- | --- |
| Wave Type | Triangle, Sawtooth, Square, Pulse, PWM | Sawtooth | Selects the tonal waveform; PWM varies pulse width at its own rate. |
| Feet | 32', 16', 8', 4', WN | 8' | Lower feet values raise the octave; WN selects white noise instead of a tonal waveform. |
| PWM Speed | 0.6–12 Hz | 2 Hz | Pulse-width modulation rate for the PWM waveform; independent of LFO Speed. |
| Pitch | -1 to +1 semitone | 0 | Fine tuning around the played note. |
| Glissando | 0–208 ms per semitone | 0 | Steps between overlapping notes in semitones. Zero is immediate; editing the time affects an active slide. |
| Filter Type | Original, Modern | Original | Selects the two-pole or four-pole behavioral low-pass model. |
| Cutoff | 20–20,000 Hz | 20,000 Hz | Base cutoff before EG, LFO and breath modulation. |
| Resonance | 0–1 | 0.2 | Original uses Low/High (threshold 0.5); Modern uses continuous resonance. |
| VCF EG Depth | 0–1 | 0 | Amount of envelope-driven cutoff increase. |
| VCA EG Depth | 0–1 | 1 | Blends note-gated level at 0 with envelope-controlled level at 1. Zero still becomes silent after note release. |
| Attack | 3.96–4403.96 ms | 100 ms | RC time constant; a fresh attack reaches the peak after twice this value. |
| Decay | 3.96–4403.96 ms | 100 ms | RC time constant for the approach to Sustain. |
| Sustain | 0–1 | 0.8 | Held envelope level. |
| Release | 3.96–4403.96 ms | 100 ms | RC time constant for the return to zero. |
| LFO Speed | 0.8–21 Hz | 5 Hz | Pitch/cutoff modulation rate. |
| LFO Target | VCO, VCF | VCO | Routes the LFO to pitch or cutoff. |
| Mod Depth / modulation wheel | 0–1 | 0 | LFO amount; at zero, LFO Speed/Target do not create audible modulation. |
| Pitch Bend | -1 to +1 | 0 | Live bend, scaled separately by the up/down ranges. |
| Pitch Bend Up | 0–12 semitones | 12 | Maximum upward bend. |
| Pitch Bend Down | 0–12 semitones | 0 | Maximum downward bend; the initial value disables downward bending. |
| Breath Input | 0–1 | 0 | Live breath-controller value, received through MIDI CC2/34. |
| Breath VCF | 0–1 | 0 | Sensitivity of cutoff to breath input. |
| Breath VCA | 0–1 | 0 | At zero, breath does not affect gain; at one, zero Breath Input mutes the sound. |
| Volume | 0–1 | 0.7 | Final level control with a nonlinear response. |

Envelope times are RC time constants. Retriggering from a residual level can
shorten attack; changing a running stage's time changes its remaining duration
without resetting its level.

Use **OVERSAMPLING** at the bottom right of the panel to select **OFF (1x), 2x,
4x, 8x or 16x**. The default is **4x**. The same selection applies to playback
and export, so exporting does not automatically change the sound. Higher factors
can reduce aliasing but use more CPU. The selection is saved with the project
and does not change when loading or saving a sound preset. Projects without
this setting restore at 4x. All factors, including OFF, retain 16 host samples
of reported latency. Changing factors preserves held notes and envelope timing;
the filter state settles through a short transition.

## Factory and User Presets

Click the preset name or its downward arrow under **MEMORY** to open the full
preset list. **Factory** (Default and 38 named sounds) and **User** headings
group the names in one menu. A checkmark identifies the current preset; an empty
User section shows **No presets**. The list uses the operating system's native
menu: Windows splits longer lists into columns; macOS scrolls long lists within
the available screen space. All sound names remain directly selectable.
Each patch name shows its saved category in brackets, for example
**Acid Bass [Bass]** or **Dark Drone [Texture]**. User presets with a category
show it in the same way; presets without a category show just their name.
Select a name or use `<` / `>` to move through the list. The named sounds and
manual panel settings are listed in [factory presets](Factory-presets.md).

- **Save:** enter a name without the `.xml` extension to write the current sound
  to a user preset. Replacing an existing user file requires confirmation.
  Factory resources remain unchanged.
- **Rename:** rename the selected user preset. If the filename already exists, a
  numbered suffix is added. Rename retains unsaved sound edits without writing
  them into the preset file.
- **Delete:** remove the selected user preset after confirmation. Deleting the selected preset loads Default. Factory presets cannot be
  renamed or deleted.
- **Import XML:** load sound controls from an XML file. Use Save to keep an imported
  sound in the user preset directory; importing alone does not copy the file there.

Names must be nonempty filenames of at most 128 UTF-8 bytes, without leading or
trailing spaces, trailing dots, path separators, control characters or reserved
Windows names such as CON. File operation failures are reported in the editor.

User XML files are stored in:

| Platform | Directory |
| --- | --- |
| Windows | `%APPDATA%\CheapSynth01\UserPresets` |
| macOS | `~/Library/Application Support/CheapSynth01/UserPresets` |

The panel list refreshes after in-app save/rename/delete operations and when the
editor opens. Host preset names and snapshots are fixed when the instance starts;
create a new instance to refresh the host catalogue after filesystem changes.
AUv2 and VST3 provide host preset integration; CLAP and standalone use the panel
controls. See [host presets and state](iPlug2-host-integration.md).

## Preset Files and DAW Sessions

| State | Sound controls / bend ranges | Volume | Breath Input, Pitch Bend, Mod Depth | Held notes |
| --- | --- | --- | --- | --- |
| Preset save/load | Stored and restored | Omitted; current value retained | Omitted; current values retained | Not stored; selection retains held notes |
| DAW session save/restore | Stored and restored | Stored and restored | Omitted; current values retained | Not stored; restoration clears held notes |

Breath sensitivity is a sound control; Breath Input is a live performance value.
Saved XML uses `schema="1"`; XML without a schema is also supported.
Unsupported or malformed schema values are rejected before changing any
state. Missing saved controls restore their initialization defaults rather than
values from the previous sound. Missing bend ranges default to
12 semitones up and 0 down. Preset loading retains Volume,
Oversampling and live performance values; session restoration retains only live
performance values and defaults missing Volume and Oversampling to 0.7 and 4x.

XML supports optional `id`, `author`, `category` and `description` attributes on
`Parameters`, plus a `TAGS` element containing one `TAG` text element per tag.
For example (omitted sound controls restore their defaults):

```xml
<Parameters schema="1" id="example-patch" author="Your name"
            category="Bass" description="Use the modulation wheel for vibrato.">
  <TAGS>
    <TAG>Warm</TAG>
    <TAG>PWM</TAG>
  </TAGS>
  <PARAM id="CUTOFF" value="1200"/>
</Parameters>
```

Metadata can be edited in the XML file and loaded through **Import XML**. It is
preserved in saved presets and DAW sessions. Missing metadata is empty; empty tag
elements are ignored, and tag text/order is otherwise preserved. Categories and
tags are free text; they do not change the sound.

Every new user preset receives a UUID v4 ID. **Save As** copies the descriptive
metadata and assigns a new ID; overwrite and rename retain the existing ID.
User files without an ID receive one on their first save. Factory XML
contains fixed IDs, which must remain unchanged when a factory file is renamed.
Session restoration looks up a unique ID before the filename, so renaming a
file retains its identity. IDs are opaque strings, not paths. If duplicate IDs
exist (for example after copying a file outside the app), a matching filename is
required; an ambiguous ID never selects an arbitrary copy. Sessions without
IDs use filenames or the saved program index.

MIDI Program Change messages are ignored.

## If There Is No Sound

Check the standalone output device or DAW track monitoring, held note and Volume.
With Breath VCA at one and Breath Input at zero, breath control mutes the output;
reduce Breath VCA or send breath-controller input. Some factory sounds use breath
sensitivity. Sustain zero with a short Decay creates a brief sound rather than a
held tone. WN selects noise and ignores the tonal waveform choice.

For cutoff modulation from the LFO, select VCF as its target and raise Modulation.
The factory programs preserve the current modulation wheel and breath input;
selecting a sound does not move those performance controls.

## Host Parameter Interaction

Parameters have VCO, VCF, VCA, EG, LFO and Performance groups for hosts that display
parameter groups. Their IDs and order are fixed. Attack, Decay and Release
are displayed and entered in milliseconds; Glissando uses milliseconds per
semitone. The DSP and XML preset/session values remain in seconds. EG times are RC time
constants, with an assumed 10% midpoint A taper. Decay and Release settle after
about 9.21 time constants. See [EG timing assumptions](EG-RC-timing.md).

Right-clicking a parameter control uses iPlug2's host context menu in VST3 hosts
that support it. Available commands depend on the DAW. Double-click a slider or
knob to reset its default, or click its value to type a number in the shown unit.
Native editor and DAW interaction verification remains pending.

## Display Scale and Help

Open **Menu** in the header to select **Display scale** from 75% to 200%. The
current preset scale is checked; the submenu title also shows the current scale
when adjusted by dragging the editor corner. Changing scale keeps the keyboard
and monitor open or closed. In AUv2 hosts that resize the editor container,
the editor scales uniformly to fit it while keeping the current panel layout,
within the same 75–200% range. A container with a different aspect ratio may
leave unused space. Reopening the editor keeps the display scale and starts
with the keyboard/monitor closed. This setting affects the editor only.

The menu also opens the user guide, product website and issue tracker in your
browser.

Click the **CheapSynth01** logo or choose **Menu > About CheapSynth01** to see
the version, active format and credits. Each plug-in shows its own format logo.
The standalone app shows **Standalone**. The **Product website** and **GitHub**
buttons open in your browser.

Opening About releases notes played with the mouse or computer keyboard. External
MIDI keeps working. Press Escape, click the close button or click outside the
panel to return to the editor.
