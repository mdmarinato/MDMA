# FM-1 controls · development build

[Screens](screens.md) · [Performance and MIDI](performance.md) · [Projects and rollback](production.md)

[RC1 controls](https://github.com/mdmarinato/MDMA/blob/f4600c1/docs/controls.md) · [Stable controls](https://github.com/mdmarinato/MDMA/blob/v0.8.5/docs/controls.md)

## Panel labels

Turn **SELECT** to highlight a row. **SEL** is a separate button beside **FX**. In **GLO** and **ADVANCED**, use **OCT+** to open or confirm and **OCT-** to cancel or go back. Hold **GLO** for help.

| Panel | Labels from left to right |
| --- | --- |
| Encoders | MASTER · SELECT · KNOB1 · KNOB2 · KNOB3 · KNOB4 |
| Lower encoders | PRESETS · ALGORITHM |
| Navigation | OCT- · OCT+ |
| Top buttons | FX · SEL · ENV · LFO · EDIT · GLO |
| Bottom buttons | HOME · SAVE · ARP · SEQ · PLAY/STOP · REC |
| Raised keys | OP1 · OP2 · OP3 · OP4 · OP5 · OP6 · PIT · GLO · MONO · POLY · unmarked |

The raised GLO key is between PIT and MONO. Use the GLO **button** beside EDIT for settings.

## Play, shape and mix

Start in LIST with the layers off. Press PLAY/STOP for drums and bass. Turn SELECT to choose a layer and play the white keys. Use MASTER for overall volume.

Tap GLO for settings. Release a held GLO to close help.

| In LIST, MAP or MIXER | What you hear or see |
| --- | --- |
| Tap EDIT | Shape the selected layer with the four SOUND knobs. Tap again to recover the previous bank. |
| Hold EDIT and turn KNOB1–KNOB4 | Change Tone, Echo, Space and Drive across the mix. Release EDIT to return smoothly. |
| Tap FX | Cycle MIX, FX and EQ. |
| Hold FX and turn SELECT | Choose a bank, including SOUND, ENV, LFO, COLOR or STUDIO. Release FX to enter it. |
| Tap ENV | Open or close the envelope bank. |
| Tap LFO | Open LFO. Tap again to cycle OFF, SINE, TRI, ENV, VEL and HOLD. Use FX to return to the main bank cycle. |
| Hold ENV or LFO | Mute or solo the selected layer after 220 ms. Release to restore the mix. |
| EDIT + FX | Open detailed EDIT. Press SEL there for the layer envelope or REC for the performance tools. Tap EDIT to return to the stage. |
| EDIT + ENV or EDIT + LFO | Open the full envelope or modulation routes. In ENV, SEL shows the existing route or links to Filter in a free slot. |

## Record into the pattern

In LIST, start playback and wait for the current bar. Select a layer and tap REC. Play white keys. **SEL keeps the take. REC cancels it.** Leaving LIST, stopping playback or changing the city, scene, selected layer, source or variation also discards an unconfirmed take. To undo after keeping, open SEQ, release all steps and press REC. SEL redoes it.

**Record without hearing the keys.** Before recording, open GLO, select RECORD MONITOR and turn ALGORITHM to OFF. Return to LIST, start playback and tap REC. The pattern keeps playing while the white keys write steps silently. SEL keeps the take and REC cancels it. Local key sound returns immediately for new presses. MIDI output remains active, so an external instrument may still sound. This session setting returns to ON at power-up.

The take overlays the current 16 steps. The keys repeat the six drum lanes in order. Multiple drums can land on one step. On Bass, Pluck, Lead and Sparks the last press on a step wins. Existing steps elsewhere stay in place. The keyboard records note starts only. Audio, note lengths, knob movements and the AMB drone stay out of the take. A full pattern store leaves the original intact. Use SAVE for a verified copy on flash.

## Shortcuts

| Where | Gesture | Result |
| --- | --- | --- |
| LIST | SEL then REC | Open the scale page, then fine tuning. |
| MAP | SEL | Switch between STATIC VIEW and LIVE VIEW. Audio continues. Tap REC for Scope. |
| MIXER | SEL | Choose Levels, Scope, Space / FX, mix A/B or Encoder Test. Turn SELECT and confirm with SEL. |
| MIXER | REC | Jump to the A/B entries. REC leaves the mixer menu. |
| Performance tools | Hold REC and turn SELECT | Release to choose a [tool](lab.md). Tap REC to advance one tool. |
| SEQ on DRUMS | Hold SEQ and tap SEL | Mute groups. Finish any proposed rhythm first. |
| SEQ | Hold SEQ and tap OCT- or OCT+ | Copy or paste. With all steps released, REC undoes and SEL redoes. |
| GLO | Choose MIDI LEARN, press OCT+ | Turn SELECT to choose a target. Press OCT+ to arm it. Move one MIDI controller. ENV clears the assignment. |

## Stage views and keyboard

HOME cycles through **LIST → MAP → MIXER → LIST**. From another page, HOME returns to LIST. Turn SELECT in any stage view to choose a layer while the groove plays. Look for the selection marker at the bottom left of LIST or the top left of MAP and MIXER.

| Control | Action |
| --- | --- |
| Black keys 1–4, from the left | Select INTRO, GROOVE, TENSION or PEAK for the current city’s drum scene. The LED and LIST follow the key immediately. Playback takes the last selection at the next bar. ARP uses the same four choices. |
| Black keys 5–10 | Toggle DRUMS, BASS, AMB, PLUCK, LEAD and SPARKS, in that order. In LIST, MAP and MIXER, the key also selects that layer. In EDIT, the selected layer stays in focus. ARP keeps the selected instrument. Drum SEQ uses these keys for lane mutes. |
| Black key 11 | Silence the active layers. Press again to recall that combination. Layers with volume at zero stay silent. In drum SEQ this key mutes all lanes when none are muted and clears all mutes otherwise. In ARP it toggles the arpeggiator. |
| White keys | Play the selected layer in the city's scale. In SCL they select the root note. In SEQ they edit steps except on AMB, where they play the drone. |
| PLAY/STOP | Reverse the on/off state of DRUMS and BASS independently. If only DRUMS is on, it turns DRUMS off and BASS on. |
| PRESETS | Choose a city. During playback **NEXT > city** shows the destination until the next bar, even if you change pages. Turn back to the active city to cancel. In GLO and SAVE the selection takes effect immediately. |
| ALGORITHM | Cycle through eight variations of the selected layer on stage outside LFO or in SEQ. |
| Hold EDIT and turn PRESETS | On stage, borrow the selected layer from another city. Hold EDIT briefly before turning. |
| LFO / ENV | On stage, hold LFO to solo the selected layer or ENV to mute it. Release to return to the mix you had before holding the button. |
| OCT- / OCT+ | In EDIT, the SOUND bank, ARP, ROUTES, ENV, TUNING, MUTES, SCOPE and SEQ, step through layers in LIST order. In SEQ release the step first. On other stage banks or in SCL, tap to change tempo by 1 BPM. Hold to sweep toward 60 or 240 BPM. BPM RELEASE in GLO determines what happens on release. |
| REC | In LIST, tap during playback to record or cancel a take. Hold for 600 ms to change skins. In MIXER, tap for mix A/B. |
| ARP | Open [ARP](screens.md#arpeggiator) ready to play. Hold white keys. Release them to stop, or press ARP again to exit. |

## MIX, FX and EQ

On stage, press FX to cycle through the three banks in the current view. From SOUND, FX selects effects. HOME keeps the bank between stage views. In EDIT, FX goes to MIXER with MIX selected.

| Bank | KNOB1 | KNOB2 | KNOB3 | KNOB4 |
| --- | --- | --- | --- | --- |
| MIX | Volume | Pan | Filter | Resonance |
| FX | Reverb | Delay | Phaser | Drive |
| EQ | Low | Low mid | High mid | High |
| ENV | Attack | Decay | Sustain | Release |
| LFO | Route A–D | Target | Depth | Rate |

In MIX and FX, a slow click moves one unit. Fast turns build up to ten units per click. Reversing direction or changing banks resets acceleration. EQ moves in 1 dB steps from −9 to +6 dB. To check the low end of BASS, hold LFO as you adjust LO, then release to hear it with the drums.

**Check audio load.** Choose MIXER → SEL → ENCODER TEST to reset the peak timer and measure movement. REC returns to the mixer. [Processing under pressure](lab.md#processing-under-pressure)

## EDIT · tone controls

OCT- and OCT+ move through **DRUMS → BASS → AMB → PLUCK → LEAD → SPARKS** in either direction, wrapping at both ends. ROUTES, ENV, TUNING, MUTES and SCOPE share the selected layer with EDIT. The layer name appears beside the city unless a city change is queued. The selected slot, pitch class, mute group and tempo stay in place. Tuning affects all pitched layers, mute groups affect the drum lanes and Scope displays the full mix.

Press EDIT + FX on stage to open the parameters. Tap EDIT to return to the previous view. Use OCT- or OCT+ to switch layers. Each knob adjusts one row. Turn SELECT to highlight a row and ALGORITHM to switch its mode. You can also hold EDIT and turn SELECT to switch layers.

| Layer | KNOB1 | KNOB2 | KNOB3 | KNOB4 |
| --- | --- | --- | --- | --- |
| DRUMS | TONE | DECAY · duration | PUNCH · attack | DRIVE · distortion |
| BASS | CUTOFF · filter cutoff | Resonance | ENVELOPE AMOUNT · envelope depth | ENVELOPE DECAY · envelope decay |
| AMB | CUTOFF | MIST · texture | DRIFT · movement | FADE · transition |
| PLUCK | CUTOFF | RESONANCE | DECAY | DETUNE |
| LEAD | CUTOFF | RESONANCE | GLIDE · slide between notes | GHOST RATE · ghost speed |
| SPARKS | CUTOFF | RESONANCE | DECAY | SWEEP |

## SEQ · steps and fills

**Mute any drum.** Open SEQ on DRUMS. Tap black keys **5–10** for KICK, HAT, OPEN, CLAP, PERC and NOISE. Hold LFO and tap a key to isolate one lane. Release LFO and tap other keys to add them. Press black key 11 to mute the full kit or, if any lane is muted, restore all six lanes.

[Step rules, locks and the melodic sequencer](performance.md#edit-a-drum-step)

- **Queue a live fill.** With DRUMS playing in LIST, MAP or MIXER, hold SEQ for about 0.35 seconds. FILL QUEUED means the fill is queued. Hold again before it starts to cancel. FILL appears while it plays.
- **Open the grid.** Tap SEQ. With no step held, OCT-, OCT+ or KNOB4 selects the layer. SEQ remembers its own layer independently of EDIT. In DRUMS, SELECT chooses KICK, HAT, OPEN, CLAP, PERC or NOISE. When a layer other than DRUMS is selected, turn SELECT to choose another layer. Tap SEQ to leave.
- **Edit a drum step.** The 16 white keys correspond to the 16 steps. Tap a key to toggle its step in the selected lane. The first bank lists velocity, timing, attack and release. Hold a step for about 0.3 seconds and turn KNOB1–KNOB4 to adjust velocity, timing offset, attack or release. Press ENVELOPE for rules and again for step effects. Editing an inactive step turns it on.
- **Try a variation.** On DRUMS with the steps released, turn KNOB1 to generate a rhythm. Turn KNOB2 right to listen, KNOB3 right to apply or either left to cancel. Leaving SEQ also cancels. Tap steps to revise proposed hits. Apply before editing velocity, rules or locks. REC undoes an applied rhythm. If DRUMS is off, listening brings it in for two bars, then leaves the rhythm pending. Existing lane mutes still apply. With external sync, send MIDI Start and clock.

**Grid marks.** Prisma varies the height of edited hits. Classic adds a velocity stripe. Broken hits show reduced probability, a short underline marks intervals or repeats, and a dot above the column marks a lock. Hold the step to check its values.

## SCL · scale

From LIST, press SEL to open SCALE. Turn the SELECT encoder or KNOB1 to choose the root note. The first 12 white keys also select the 12 roots, starting at A. ALGORITHM or KNOB2 switches between major and minor. Press SEL again to return to LIST.

## GLO · tempo, modes and cities

Turn SELECT to scroll, ALGORITHM to edit a value and PRESETS to choose a city. KNOB1–KNOB4 adjust BPM RELEASE, SWING, BASS MODE and LEAD MODE. Use OCT+ for actions and OCT- to cancel or return.

| Row | Setting |
| --- | --- |
| BPM RELEASE | AUTO returns to the starting tempo when you release OCT after a sweep. MANUAL keeps the tempo reached. |
| CLOCK | Select internal timing or external sync over USB or TRS. |
| SWING | Set the city's swing from 0 to 40%. |
| BASS MODE / LEAD MODE | Switch the corresponding layer between HOLD and ALIEN. |
| SKIN | Choose Prisma or Classic for this session. |
| CITY COLOR | Use DEFAULT for the [city accent](skins.md) or select one of 19 colors for this city until restart. |
| SYSTEM | Press OCT+ for firmware, flash, memory and audio timing. OCT+ resets the meters. OCT- returns to GLO. |
| GENERATE CITY | Add one of 16 generated cities. The device holds up to eight cities, including the three factory cities. |
| DELETE CITY | Delete the selected generated city. The factory cities Búzios, Rio and Ibiza are protected. |
| RESET CITIES | Turn ALGORITHM to choose CURRENT CITY or ALL CITIES. CURRENT CITY resets the selected city’s settings and patterns. ALL CITIES restores the three factory cities to their defaults and removes every generated city. |
| RECORD MONITOR | ON auditions local white keys during a take. OFF records silently. Playback and MIDI continue. |
| MIDI LEARN | OCT+ opens [controller assignments](performance.md#midi). OCT- cancels or returns to GLO. |
| ADVANCED | OCT+ opens the [instrument tools](advanced.md). |

To generate, delete or reset, press OCT+ to open the confirmation. Press OCT+ again to proceed or OCT- to cancel.

## SAVE · store and recall

Press SAVE. Turn SELECT to choose a row and PRESETS to choose the city. Check the name on screen. Press OCT+ twice to confirm, or OCT- to cancel. Press SAVE to return to LIST.

| Row | Action |
| --- | --- |
| MAIN SAVE | Turn ALGORITHM to choose ALL CITIES or CURRENT CITY. First save the entire set if the list has changed. |
| CITY BACKUP | Turn ALGORITHM to choose SAVE, LOAD or DELETE when a copy is available. Check the city name before confirming. This is the former POINT 2 slot. |

Autosave normally waits for 33 seconds of silence. **CURRENT CITY pauses autosave** to protect unsaved edits in other cities. Save ALL CITIES or restart to resume autosave. Restarting discards uncommitted edits. Wait for CITY SAVED (one city) or SAVED AND VERIFIED (all cities) before powering down.

A factory reset of ALL CITIES clears a city-only pause. If you changed project format, use ALL CITIES to keep the change.

Use CITY BACKUP before experimenting. Choose LOAD to recall that city. Use MAIN SAVE to keep the result. [Project mode and compatibility](production.md#step-memory-and-migration)
