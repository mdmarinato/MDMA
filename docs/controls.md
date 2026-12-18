# FM-1 controls · MDMA 0.8.5-rc4

[One test package](../downloads/v0.8.5-rc4/README.md) · [Screens](screens.md) · [Projects and rollback](production.md) · [Published 0.8.2 controls](https://github.com/mdmarinato/MDMA/blob/v0.8.2/docs/controls.md)

## Play, shape and mix

1. In **LIST**, press PLAY with the layers off. Turn SELECT to choose a layer. Play the white keys. Black keys 1–4 choose Intro, Groove, Tension or Peak, including in ARP. Your choice stays in place.
2. Press HOME twice to reach **MIXER**. Tap EDIT to put the four tone controls under your fingers. Play and turn the knobs. Tap EDIT again for the previous mix, effects or EQ bank. FX cycles the banks. The six meters stay visible.
3. For a temporary change across the whole mix, hold EDIT and turn the knobs for Tone, Echo, Space and Drive. Release EDIT to return. For detailed sound design, tap EDIT from LIST or MAP. FX takes you from that editor to MIXER on the same instrument.
4. Hold REC in LIST to switch skins. **Prisma** uses bars for the four stage controls and dots for variations. **Classic** also shows exact values and key numbers. Both run in the same firmware.

![LIST, MIXER in sound mode, manual ARP and a proposed drum rhythm in Prisma and Classic](screens/rc4-live.png)

## Record into the pattern

In LIST, start playback and wait for the current bar. Select a layer and tap REC. Play white keys. **SEL keeps the take. REC cancels it.** Leaving LIST, stopping playback or changing the city, scene, selected layer, source or variation also discards an unconfirmed take. To undo after keeping, open SEQ, release all steps and press REC. SEL redoes it.

The take overlays the current 16 steps. The keys repeat the six drum lanes in order. Multiple drums can land on one step. On Bass, Pluck, Lead and Sparks the last press on a step wins. Existing steps elsewhere stay in place. The keyboard records note starts only. Audio, note lengths, knob movements and the AMB drone stay out of the take. A full pattern store leaves the original intact. Use SAVE for a verified copy on flash.

## Shortcuts

| Where | Gesture | Result |
| --- | --- | --- |
| LIST, MAP, MIXER, EDIT | Tap LFO or ENV | Open modulation routes or envelope. Tap again to return. SEL in ENV links to Filter in a free slot or shows the existing route. |
| LIST, MAP, MIXER | Hold LFO or ENV for 220 ms | Solo or mute while held. Release to restore the mix. |
| EDIT | SEL | Studio opens at Color. Turn SELECT for the other banks. |
| MIXER | SEL | Choose Levels, Scope, Space / FX, mix A/B or Encoder Test. Turn SELECT and confirm with SEL. |
| MIXER | REC | Jump to the A/B entries. REC leaves the mixer menu. |
| LIST | SEL then REC | Open the scale page, then fine tuning. |
| SEQ on DRUMS | Hold SEQ and tap SEL | Mute groups. Finish any proposed rhythm first. |
| SEQ | Hold SEQ and tap OCT− or OCT+ | Copy or paste. REC undoes and SEL redoes. |
| GLO | Choose MIDI LEARN, press SEL | Turn SELECT to choose a target. Press SEL to arm it. Move one MIDI controller. ENV clears the assignment. |

Hold **EDIT** for half a second to see the current controls. Release to return. The display spells out the hardware labels. SELECT KNOB means turn SELECT. SELECT BUTTON means press SEL. RECORD is REC, ENVELOPE is ENV, OCTAVE is OCT, GLOBAL is GLO and SEQUENCER is SEQ.

- **Performance tools** — Tap EDIT, release it and press REC for [Mod Routes](lab.md). Tap REC to advance. Hold REC for 350 ms and turn SELECT to jump between tools.
- **MAP** — Press SEL to freeze or resume the display without stopping the audio. Press REC for [Scope](lab.md#scope-and-diagnostics).
- **SEQ** — Release all steps and press REC to undo the last edit.

[Live performance](performance.md) · [Prisma and Classic](skins.md) · [MIDI](performance.md#midi) · [Backups](backup.md)

**Play your first groove.** Press HOME until the six layers appear. The highlighted scene shows your selection. Turn PRESETS to choose a city. If all layers are off, press PLAY/STOP to turn on DRUMS and BASS. Press the second black key to select the GROOVE scene. Turn MASTER to set the overall volume.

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
| ALGORITHM | Cycle through eight variations of the selected layer on stage or in SEQ. |
| Hold EDIT and turn PRESETS | On stage, borrow the selected layer from another city. Hold EDIT briefly before turning. |
| LFO / ENV | On stage, hold LFO to solo the selected layer or ENV to mute it. Release to return to the mix you had before holding the button. |
| OCT− / OCT+ | In EDIT, MIXER sound mode, ARP, ROUTES, ENVELOPE and SEQ, step through layers in LIST order. In SEQ release the step first. On stage or in SCL, tap to change tempo by 1 BPM. Hold to sweep toward 60 or 240 BPM. BPM RELEASE in GLO determines what happens on release. |
| REC | In LIST, tap during playback to record or cancel a take. Hold for 600 ms to change skins. In MIXER, tap for mix A/B. |
| ARP | Open [ARP](screens.md#arpeggiator) ready to play. Hold white keys. Release them to stop, or press ARP again to exit. |

## MIX, FX and EQ

On stage, press FX to cycle through the three banks in the current view. In MIXER sound mode, FX selects effects. HOME keeps the bank between stage views. In EDIT, FX goes to MIXER with MIX selected.

| Bank | Knob 1 | Knob 2 | Knob 3 | Knob 4 |
| --- | --- | --- | --- | --- |
| MIX | Volume | Pan | Filter | Resonance |
| FX | Reverb | Delay | Phaser | Drive |
| EQ | Low | Low mid | High mid | High |

In MIX and FX, a slow click moves one unit. Fast turns build up to ten units per click. Reversing direction or changing banks resets acceleration. EQ moves in 1 dB steps from −9 to +6 dB. To check the low end of BASS, hold LFO as you adjust LO, then release to hear it with the drums.

**Check audio load.** Choose MIXER → SEL → ENCODER TEST to reset the peak timer and measure movement. REC returns to the mixer. [Processing under pressure](lab.md#processing-under-pressure)

## EDIT · tone controls

OCT− and OCT+ move through **DRUMS → BASS → AMB → PLUCK → LEAD → SPARKS** in either direction, wrapping at both ends. ROUTES and ENVELOPE follow the same layer as EDIT. The selected Mod Routes slot stays in place. TUNING, MUTES, SCOPE and SYSTEM operate across layers, so OCT and PRESETS leave the layer and tempo alone there.

Tap EDIT to open the parameters. Tap again to return to LIST. Use OCT− or OCT+ to switch layers. Each knob adjusts one row. Turn SELECT to highlight a row and ALGORITHM to switch its mode. You can also hold EDIT and turn SELECT to switch layers.

| Layer | Knob 1 | Knob 2 | Knob 3 | Knob 4 |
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
- **Open the grid.** Tap SEQ. With no step held, OCT−, OCT+ or knob 4 selects the layer. SEQ remembers its own layer independently of EDIT. In DRUMS, SELECT chooses KICK, HAT, OPEN, CLAP, PERC or NOISE. When a layer other than DRUMS is selected, turn SELECT to choose another layer. Tap SEQ to leave.
- **Edit a drum step.** The 16 white keys correspond to the 16 steps. Tap a key to toggle its step in the selected lane. The first bank lists velocity, timing, attack and release. Hold a step for about 0.3 seconds and turn knobs 1–4 to adjust velocity, timing offset, attack or release. Press ENVELOPE for rules and again for step effects. Editing an inactive step turns it on.
- **Try a variation.** On DRUMS with the steps released, turn knob 1 to generate a rhythm. NEW RHYTHM stays visible. Turn knob 2 right to listen, knob 3 right to apply or either left to cancel. Leaving SEQ also cancels. Tap steps to revise proposed hits. Apply before editing velocity, rules or locks. REC undoes an applied rhythm.

**Grid marks.** Prisma varies the height of edited hits. Classic adds a velocity stripe. Broken hits show reduced probability, a short underline marks intervals or repeats, and a dot above the column marks a lock. Hold the step to check its values.

## SCL · scale

From LIST, press SEL to open SCALE. On MAP, SEL switches between live and manual positions while audio continues. Turn the SELECT encoder or knob 1 to choose the root note. The first 12 white keys also select the 12 roots, starting at A. ALGORITHM or knob 2 switches between major and minor. Press SEL again to return to LIST.

## GLO · tempo, modes and cities

Press GLO to open or close the page. Turn SELECT to scroll through twelve rows. The side rail shows the visible section. The footer stays below the list. For settings, turn ALGORITHM or press OCT−/+ to change the value. PRESETS selects a city. Knobs 1–4 still adjust BPM RELEASE, SWING, BASS MODE and LEAD MODE in that order. The headings separate timing, sound and display, city creation and destructive actions.

| Row | Setting |
| --- | --- |
| BPM RELEASE | AUTO returns to the starting tempo when you release OCT after a sweep. MANUAL keeps the tempo reached. |
| CLOCK | Select internal timing or external sync over USB or TRS. |
| SWING | Set the city's swing from 0 to 40%. |
| BASS MODE / LEAD MODE | Switch the corresponding layer between HOLD and ALIEN. |
| SKIN | Choose Prisma or Classic for this session. |
| CITY COLOR | Use DEFAULT for the [city accent](skins.md) or select one of 19 colors for this city until restart. |
| SYSTEM | Press OCT+ for firmware, flash, memory and audio timing. Press GLO to return. |
| GENERATE CITY | Add one of 16 generated cities. The device holds up to eight cities, including the three factory cities. |
| DELETE CITY | Delete the selected generated city. The factory cities Búzios, Rio and Ibiza are protected. |
| RESET CITIES | Turn ALGORITHM to choose CURRENT CITY or ALL CITIES. CURRENT CITY resets the selected city’s settings and patterns. ALL CITIES restores the three factory cities to their defaults and removes every generated city. |
| MIDI LEARN | Press SEL to open the [controller assignments](performance.md#midi). GLO returns to settings. |

To generate, delete or reset, press OCT+ to open the confirmation. Press OCT+ again to proceed or OCT− to cancel.

## SAVE · store and recall

Press SAVE. Turn SELECT to choose a row and PRESETS to choose the city. Check the name on screen. Press OCT+ twice to confirm, or OCT− to cancel. Press SAVE to return to LIST.

| Row | Action |
| --- | --- |
| MAIN SAVE | Turn ALGORITHM to choose ALL CITIES or CURRENT CITY. First save the entire set if the list has changed. |
| CITY BACKUP | Turn ALGORITHM to choose SAVE, LOAD or DELETE when a copy is available. Check the city name before confirming. This is the former POINT 2 slot. |

Autosave normally waits for 33 seconds of silence. **CURRENT CITY pauses autosave** to protect unsaved edits in other cities. Save ALL CITIES or restart to resume autosave. Restarting discards uncommitted edits. Wait for CITY SAVED (one city) or SAVED AND VERIFIED (all cities) before powering down.

A factory reset of ALL CITIES clears a city-only pause. If you changed project format, use ALL CITIES to keep the change.

Use CITY BACKUP before experimenting. Choose LOAD to recall that city. Use MAIN SAVE to keep the result. [Project mode and compatibility](production.md#step-memory-and-migration)
