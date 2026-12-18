# FM-1 controls · MDMA 0.8.2

**0.8.5-rc3 development controls.** Hold EDIT and turn knobs 1–4 for Tone, Echo, Space and Drive. Release to return. In SEQ, hold SEQ and tap OCT− to copy or OCT+ to paste. REC undoes and SEL redoes the paste. [Playing and migration guide](production.md)

[Testing 0.8.5-rc2? See SYSTEM, MAP and Levels](../downloads/v0.8.5-rc2/README.md#audio-test)

[Studio, project mode and export](production.md) · [Software report](qualification.md)

[Visual guide](screens.md) · [Menu help](screens.md#menu-help) · [Safe boot](screens.md#safe-boot)

Hold **EDIT** for half a second to see the current controls. Release to return. The display spells out the hardware labels. SELECT KNOB means turn SELECT. SELECT BUTTON means press SEL. RECORD is REC, ENVELOPE is ENV, OCTAVE is OCT, GLOBAL is GLO and SEQUENCER is SEQ.

- **Performance tools** — Tap EDIT, release it and press REC for [Mod Routes](lab.md). Tap REC to advance. Hold REC for 350 ms and turn SELECT to jump between tools.
- **MAP** — Press SEL to freeze or resume the display without stopping the audio. Press REC for [Scope](lab.md#scope-and-diagnostics).
- **SEQ** — Release all steps and press REC to undo the last edit.

[Live performance](performance.md) · [Prisma and Classic](skins.md) · [MIDI](performance.md#midi) · [Backups](backup.md)

**Play your first groove.** Press HOME until the six layers appear. The LIST title shows INTRO, GROOVE, TENSION or PEAK. Turn PRESETS to choose a city. If all layers are off, press PLAY/STOP to turn on DRUMS and BASS. Press the second black key to select the GROOVE scene. Turn MASTER to set the overall volume.

## Stage views and keyboard

HOME cycles through **LIST → MAP → MIXER → LIST**. From another page, HOME returns to LIST. Turn SELECT in any stage view to choose a layer while the groove plays. Look for the selection marker at the bottom left of LIST or the top left of MAP and MIXER.

| Control | Action |
| --- | --- |
| Black keys 1–4, from the left | Select INTRO, GROOVE, TENSION or PEAK for the current city’s drum scene. The LED and LIST follow the key immediately. Playback takes the last selection at the next bar. In ARP these keys build the chain. |
| Black keys 5–10 | Toggle DRUMS, BASS, AMB, PLUCK, LEAD and SPARKS, in that order. In LIST, MAP and MIXER, the key also selects that layer. In EDIT, the selected layer stays in focus. Drum SEQ and ARP have their own black key mappings. |
| Black key 11 | Silence the active layers. Press again to recall that combination. Layers with volume at zero stay silent. In drum SEQ this key mutes all lanes when none are muted and clears all mutes otherwise. In ARP it toggles the arpeggiator. |
| White keys | Play the selected layer in the city's scale. In SCL they select the root note. In SEQ they edit steps except on AMB, where they play the drone. |
| PLAY/STOP | Reverse the on/off state of DRUMS and BASS independently. If only DRUMS is on, it turns DRUMS off and BASS on. |
| PRESETS | Choose a city. During playback **NEXT > city** shows the destination until the next bar, even if you change pages. Turn back to the active city to cancel. In GLO and SAVE the selection takes effect immediately. |
| ALGORITHM | Cycle through eight variations of the selected layer on stage or in SEQ. |
| Hold EDIT and turn PRESETS | On stage, borrow the selected layer from another city. Hold EDIT briefly before turning. |
| LFO / ENV | On stage, hold LFO to solo the selected layer or ENV to mute it. Release to return to the mix you had before holding the button. |
| OCT− / OCT+ | In EDIT, ARP, ROUTES, ENVELOPE and SEQ, step through layers in LIST order. In SEQ release the step first. On stage or in SCL, tap to change tempo by 1 BPM. Hold to sweep toward 60 or 240 BPM. BPM RELEASE in GLO determines what happens on release. |
| REC | In LIST, hold for 600 ms to switch between Prisma and Classic. A tap leaves the skin alone. In MIXER, toggle encoder measurement. Turn the four parameter knobs to measure encoder movement. Press REC again to resume adjusting the sound. |
| ARP | Open [ARP](screens.md#arpeggiator) ready to play. Hold white keys. Release them to stop, or press ARP again to exit. |

## MIX, FX and EQ

On stage, press FX to cycle through the three knob banks in the current view. HOME keeps the selected bank when you switch views. From another page, FX opens LIST with the effects bank selected. Each bank adjusts the selected layer. In MIXER the columns show instantaneous levels. Read the selected volume once on the VOLUME card in MIX.

| Bank | Knob 1 | Knob 2 | Knob 3 | Knob 4 |
| --- | --- | --- | --- | --- |
| MIX | Volume | Pan | Filter | Resonance |
| FX | Reverb | Delay | Phaser | Drive |
| EQ | Low | Low mid | High mid | High |

In MIX and FX, a slow click moves one unit. Fast turns build up to ten units per click. Reversing direction or changing banks resets acceleration. EQ moves in 1 dB steps from −9 to +6 dB. To check the low end of BASS, hold LFO as you adjust LO, then release to hear it with the drums.

**Check audio load.** Press RECORD in MIXER to reset the peak timer. The processor guard shows which effects or drum rates changed under load. Press RECORD again to return. [Processing under pressure](lab.md#processing-under-pressure)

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
- **Try a variation.** With DRUMS selected and the keys released, turn knob 1 to draft a HAT and PERC variation. Turn knob 2 clockwise to preview. Turn knob 3 clockwise to apply. Turn knob 2 or 3 counterclockwise to discard. Leaving SEQ also clears the draft.

**Grid marks.** Prisma varies the height of edited hits. Classic adds a velocity stripe. Broken hits show reduced probability, a short underline marks intervals or repeats, and a dot above the column marks a lock. Hold the step to check its values.

## SCL · scale

From LIST, press SEL to open SCALE. On MAP, SEL switches between live and manual positions while audio continues. Turn the SELECT encoder or knob 1 to choose the root note. The first 12 white keys also select the 12 roots, starting at A. ALGORITHM or knob 2 switches between major and minor. Press SEL again to return to LIST.

## GLO · tempo, modes and cities

Press GLO to open or close the page. Turn SELECT to scroll through eleven rows. The side rail shows the visible section. The footer stays below the list. For settings, turn ALGORITHM or press OCT−/+ to change the value. PRESETS selects a city. Knobs 1–4 still adjust BPM RELEASE, SWING, BASS MODE and LEAD MODE in that order. The headings separate timing, sound and display, city creation and destructive actions.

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
