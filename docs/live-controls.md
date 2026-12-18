# Playing live · 0.8.5-rc4 design decisions

[Roadmap](roadmap.md) · [Current test package](../downloads/v0.8.5-rc4/README.md) · [Controls](controls.md) · [Development log](progress.md)

The player tested RC3 on an FM-1 and liked the sound. Keep its voices, mixer, projects, save protection and two skins. The next test focuses on shaping a sound while playing, with both hands on the instrument. This plan supersedes the earlier proposal to move Scene Chain into an arrangement page. Leave automatic scene sequencing out of this version.

The [unified control guide](controls.md) describes the implemented shortcuts. The [device trial](hardware.md#085-rc4-trial) remains open. Note starts and drum hits are captured into a pattern. Holding a key does not create a tie, and moving a knob does not write automation.

## Four places to play

| Intention | Entry | How it should feel |
| --- | --- | --- |
| Play | HOME → LIST, MAP, MIXER | Play white keys. Choose Intro, Groove, Tension or Peak by hand with black keys 1–4. The last choice takes effect on the next bar while running and stays there. |
| Sound | Tap EDIT from LIST or MAP | Four knobs shape the selected instrument. OCT−/+ changes layer. Use FX to reach the mixer for the same instrument. |
| Sequence | SEQ | Edit a step by holding its white key. Without a held step, show the actual drum actions. Make a new rhythm, listen, keep it or cancel. |
| Mix | HOME twice from LIST | Keep all six meters in view. Tap EDIT to switch the four knobs between sound and the previous mix bank. Hold EDIT and turn the knobs for temporary Tone, Echo, Space and Drive. Release to return. |

## Control decisions

| Feedback or previous proposal | Decision for the next device test |
| --- | --- |
| DRAFT READY gives no next action | With DRUMS selected, label the knobs Generate, Listen, Apply and Layer. Show NEW RHYTHM and the choices for as long as the proposal exists. Turn K2 right to hear it, K3 right to keep it, or either left to discard. Leave SEQ to cancel. Applying is one undoable action. |
| A lone P appeared in ARP | Remove the queue, playback, indicators, shortcuts and undo entries for Scene Chain. Black keys 1–4 select scenes manually on ARP too. Keep manual fills, the arpeggiator and the musical phrases within each scene. |
| EDIT → REC hides unrelated tools | Put a direct route next to the sound, editing or mixing action that needs it. Keep the old tool picker as an optional shortcut. |
| LFO and ENV | Tap to reach routes or envelope directly. Hold on the playing pages to audition solo or mute. Preserve drum solo and step banks in SEQ. Make an unconnected envelope easy to hear without replacing existing routes. |
| SCL and Mutes | Use REC on the scale page for fine tuning. In drum SEQ use SEQ + SEL for mute groups. Preserve REC undo, SEL redo and SEQ + OCT−/+ copy and paste. |
| Studio | Use SEL in EDIT to reach sound controls and the MIXER menu to reach effects. Preserve all 14 banks, their order and their saved values. |
| Mixer and snapshots | SEL in MIXER opens levels, scope, effects, A/B and encoder checks. REC jumps to A/B. SELECT chooses and SEL confirms. Keep level meters and the spectrum outside the default sound editor. |
| MIDI Learn | Move learning to GLO. A stray controller in ARP must never change an assignment. |
| REC | Capture played notes or drum hits into the current 16-step variation from LIST during playback. Keep the take in RAM until confirmation. Do not record the audio output. Preserve hold REC for skin selection. |
| Safety | Keep existing confirmation gestures for flash and city operations. Keep HOME as the way back to LIST. Encoder turns in menus must never edit sounds behind the menu. |

## Acceptance on both skins

1. Start playback, hold a white key and switch between sound, mix and effects. Keep tempo, scene, selected instrument and held sound. Release the key and listen for stuck notes. Hold EDIT, sweep the knobs, then release and check that the saved tone is still there.
2. Play a chord in ARP and pick Peak. Wait four bars. Only a new manual selection may change the scene. Check Direct mode and the last black key.
3. Generate a drum rhythm. Check silent proposal, audible preview, cancellation, apply and undo. Verify the original pattern after canceling. Repeat with a Euclidean lane.
4. Record, discard, record again, keep and undo. Test a full project and a change of city. No partial writes and no changes to other layers.
5. Try routes, envelope, tuning, mute groups, MIDI learning and mixer snapshots without stopping playback. Check both a blank and an occupied modulation matrix.
6. Compare the RC3 reference audio, verify saves in the emulator and repeat the 60 and 100 MHz tests. Keep the published release at 0.8.2. A new physical test is needed before release.

## Visual direction from the FM-1 screenshots

The feedback on the LIST header and knob cards applies to the playing views in this test. Both skins keep identical gestures and audible changes.

| Area | Prisma | Classic |
| --- | --- | --- |
| LIST header | Identify the page as LIST. Keep the city, key, master level, transport and tempo. Use the middle space only for transient status. | Same information and priority. |
| Scenes | Highlight the active name once. Remove the repeated DRUM SCENE caption, repeated title and black-key numbers. | Highlight the active name once. Keep the black-key numbers. |
| Layer list and mixer | Keep instrument names and use visual markers for variation and activity. Hide the black-key shortcuts. | Keep the key numbers and variation values. |
| Four knob cards in LIST, MAP and MIXER | Show a label and a wide bar. Use a center mark for pan, EQ, sound changes and temporary offsets. No numeric readout on the card. | Keep the bar and precise readout, including pan direction and signed offsets. |
| Detailed editing | Keep meaningful quantities such as tempo, pitch, step position, storage and diagnostics. Show physical button names in instructions when needed. | Keep the same technical data. |

Test low, center and high positions for each knob, including pan center and the neutral position of a sound. Verify that a queued city wins the context area, a temporary gesture restores the previous bank, and a scene change leaves only one highlighted scene. Check actual 240 × 240 captures in both skins.
