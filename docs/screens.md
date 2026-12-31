# FM-1 visual guide · MDMA 1.0.0

Historical 1.0.0 visual guide; the native captures represent their own firmware version, not a new 1.2.7 capture.

[Current release · MDMA 1.3.0](https://github.com/mdmarinato/MDMA/releases/tag/v1.3.0) · [Changes](../CHANGELOG.md) · [City Designer in the cockpit ZIP](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/MDMA-Performance-1.3.0.zip) · [Verification](qualification.md)

[Skin controls](skins.md) · [Vocal and sample controls](creative-tools.md) · [Advanced](advanced.md)

## Current panel

In the staged 1.2.0 LIST, VOCAL and SAMPLE both show PUNCH, LOOP or BEAT followed by the same ON/OFF state and 55-pixel VU as the other layers. The empty clip remains OFF; Capture and Reader explain that no take exists. Tap EDIT or use EDIT + FX to open the editor. Hold FX and turn SELECT for SOUND. ENV uses the common envelope controls. LFO uses selectable A–D slots: SHAPE, PHASE, DEPTH, RATE for session audio; ALGORITHM selects the slot, never the playback mode. See [Playing 1.0.0](production.md#playing-100) before pressing PLAY with an empty slot.

Use the [hardware checklist](hardware.md) to check the display on an FM-1. The images below are archived emulator captures. They predate these controls.

## Archived 0.9.9 screens

| Prisma | Classic | Fractal |
| --- | --- | --- |
| ![Prisma LIST](screens/v0.9.9/home.png) | ![Classic LIST](screens/v0.9.9/classic-home.png) | ![Fractal LIST](screens/v0.9.9/fractal-home.png) |
| ![Vocal text entry](screens/v0.9.9/vocal-editor.png) | ![Moving bitmap](screens/v0.9.9/saver.png) | ![Display options](screens/v0.9.9/fractal-display.png) |

The eight rows stay fixed as SELECT moves. The Vocal and Sample modes appear beside their playback states.

| SPARKS | VOCAL | SAMPLE |
| --- | --- | --- |
| ![Fractal Sparks](screens/v0.9.9/fractal-sparks.png) | ![Fractal Vocal](screens/v0.9.9/fractal-vocal.png) | ![Fractal Sample](screens/v0.9.9/fractal-sample.png) |

## Navigation and Help

These 240 × 240 images show the [0.9.9 beta](qualification.md). Hold GLO on a detail page for its controls. Release it to return. Use OCT− to go back one level.

| GLO | Double GLO | Double FX |
| --- | --- | --- |
| ![Global](screens/v0.9.9/glo.png) | ![Advanced](screens/v0.9.9/menu-0.png) | ![Tools](screens/v0.9.9/menu-9.png) |

| MAP | MIXER | EDIT |
| --- | --- | --- |
| ![MAP](screens/v0.9.9/stage.png) | ![Mixer](screens/v0.9.9/mixer.png) | ![Edit](screens/v0.9.9/edit.png) |
| ![Sequence](screens/v0.9.9/seq.png) | ![Scale](screens/v0.9.9/scl.png) | ![Save](screens/v0.9.9/save.png) |

In 0.9.9, SEL on an empty SAMPLE opened Radio. In 1.0.0, REC opens Capture and ALGORITHM chooses the next format.

| Empty slot | Radio | One bar |
| --- | --- | --- |
| ![Sample](screens/v0.9.9/sample-empty.png) | ![Radio](screens/v0.9.9/sample-radio.png) | ![Loop](screens/v0.9.9/capture-loop-14.png) |

| Menu | Section | Screen | Hold GLO |
| --- | --- | --- | --- |
| Advanced | Bluetooth | [Bluetooth](screens/v0.9.9/mode-0.png) | [Help](screens/v0.9.9/detail-help-0.png) |
| Advanced | Wi-Fi | [Wi-Fi](screens/v0.9.9/mode-1.png) | [Help](screens/v0.9.9/detail-help-1.png) |
| Advanced | Radio | [Radio](screens/v0.9.9/mode-2.png) | [Help](screens/v0.9.9/detail-help-2.png) |
| Advanced | USB audio | [USB audio](screens/v0.9.9/mode-3.png) | [Help](screens/v0.9.9/detail-help-3.png) |
| Advanced | Dynamics | [Dynamics](screens/v0.9.9/mode-4.png) | [Help](screens/v0.9.9/detail-help-4.png) |
| Advanced | MIDI | [MIDI](screens/v0.9.9/mode-5.png) | [Help](screens/v0.9.9/detail-help-5.png) |
| Advanced | Scenes | [Scenes](screens/v0.9.9/mode-6.png) | [Help](screens/v0.9.9/detail-help-6.png) |
| Advanced | MIDI Monitor | [MIDI Monitor](screens/v0.9.9/mode-7.png) | [Help](screens/v0.9.9/detail-help-7.png) |
| Advanced | Battery | [Battery](screens/v0.9.9/mode-8.png) | [Help](screens/v0.9.9/detail-help-8.png) |
| Tools | Tempo | [Tempo](screens/v0.9.9/mode-9.png) | [Help](screens/v0.9.9/detail-help-9.png) |
| Tools | Sound | [Sound](screens/v0.9.9/mode-10.png) | [Help](screens/v0.9.9/detail-help-10.png) |
| Tools | Mixer | [Mixer](screens/v0.9.9/mode-11.png) | [Help](screens/v0.9.9/detail-help-11.png) |
| Tools | EQ | [EQ](screens/v0.9.9/mode-12.png) | [Help](screens/v0.9.9/detail-help-12.png) |
| Tools | FX | [FX](screens/v0.9.9/mode-13.png) | [Help](screens/v0.9.9/detail-help-13.png) |
| Tools | Sampler | [Sampler](screens/v0.9.9/mode-14.png) | [Help](screens/v0.9.9/detail-help-14.png) |
| Tools | Meters | [Meters](screens/v0.9.9/mode-15.png) | [Help](screens/v0.9.9/detail-help-15.png) |

## Archived 0.9.2 screens

Captured from the numbered 0.9.2 package in FM-1 Emu at native resolution. The current build switches skins only via **GLO → Skin**. Open [Envelope](lab.md) with EDIT + ENV and [Advanced](advanced.md) with a double tap on GLO.

| Skin | LIST | ENV | ADV |
| --- | --- | --- | --- |
| Prisma | ![Prisma list](screens/v0.9.2/prisma-list.png) | ![Prisma envelope](screens/v0.9.2/prisma-env.png) | ![Prisma Advanced](screens/v0.9.2/prisma-adv.png) |
| Classic | ![Classic list](screens/v0.9.2/classic-list.png) | ![Classic envelope](screens/v0.9.2/classic-env.png) | ![Classic Advanced](screens/v0.9.2/classic-adv.png) |

## Archived 0.8.6-rc1 screens

The following images and gestures describe RC1. Use the [current controls](controls.md) for 1.0.0.

Each row pairs the two skins at the native FM-1 resolution. Hold GLO to see controls and release to return. [RC1 control guide](https://github.com/mdmarinato/MDMA/blob/f4600c1ff6d4d15b9d20ac9c9f1c2f13e5738cf8/docs/controls.md) · [Skins](skins.md)

## On stage

| Prisma | Classic | Gesture |
| --- | --- | --- |
| ![Prisma sound](screens/prisma-live-sound.png) | ![Classic sound](screens/classic-live-sound.png) | Tap EDIT for SOUND. |
| ![Prisma adsr](screens/prisma-live-adsr.png) | ![Classic adsr](screens/classic-live-adsr.png) | Tap ENV for the envelope. |
| ![Prisma lfo](screens/prisma-live-lfo.png) | ![Classic lfo](screens/classic-live-lfo.png) | Tap LFO for modulation. Turn ALGORITHM to change slots. |
| ![Prisma banks](screens/prisma-live-banks.png) | ![Classic banks](screens/classic-live-banks.png) | Hold FX and turn SELECT to choose a bank. |
| ![Prisma take](screens/prisma-live-take.png) | ![Classic take](screens/classic-live-take.png) | Tap REC in LIST during playback. SEL keeps the pattern and REC discards it. |
| ![Prisma preview](screens/prisma-live-preview.png) | ![Classic preview](screens/classic-live-preview.png) | In drum SEQ turn knob 1 to generate and knob 2 right to listen. |

## Startup

![MDMA startup in FM-1 Emu](screens/boot.gif)

The silent animation plays once for 1.2 seconds. A key, button or encoder skips it and still performs its normal action. Hold HOME at power-on for [safe boot](#safe-boot).

## Playing live

| Prisma | Classic | Controls |
| --- | --- | --- |
| ![Prisma LIST](screens/prisma-home.png) | ![Classic LIST](screens/classic-home.png) | **LIST** The highlighted name marks the selected scene. HOME cycles through three stage views. SELECT highlights a layer. PRESETS changes city. Change skins in GLO → Skin. Turn ALGORITHM to choose a variation. Knobs 1–4 adjust volume, pan, filter and resonance. |
| ![Prisma next](screens/prisma-next.png) | ![Classic next](screens/classic-next.png) | **Pending city** During playback, turn PRESETS. NEXT remains on screen until the new bar. Turn back to cancel. |
| ![Prisma Ibiza](screens/prisma-ibiza.png) | ![Classic Ibiza](screens/classic-ibiza.png) | **Ibiza** Turn PRESETS one click clockwise from Búzios. The default is Lilac. |
| ![Prisma Rio](screens/prisma-rio.png) | ![Classic Rio](screens/classic-rio.png) | **Rio** One more click selects Rio with the Guava accent. |
| ![Prisma Generated city](screens/prisma-generated.png) | ![Classic Generated city](screens/classic-generated.png) | **Generated city** Generate a city in GLO. Both captures show the same recipe and its automatic color. |
| ![Prisma Layer switches](screens/prisma-list.png) | ![Classic Layer switches](screens/classic-list.png) | **Layer switches** Count black keys from the left. Keys 1–4 select Intro, Groove, Tension or Peak. Keys 5–10 switch Drums, Bass, Amb, Pluck, Lead and Sparks. Key 11 silences or recalls the mix. The LED and display follow scene taps immediately. The last choice takes effect at the next bar. |
| ![Prisma FX](screens/prisma-fx.png) | ![Classic FX](screens/classic-fx.png) | **Effects** Press FX once from MIX. Knob 1 reverb, knob 2 delay, knob 3 phaser, knob 4 drive. Hold LFO for solo or ENV to mute the selected layer. |
| ![Prisma EQ](screens/prisma-eq.png) | ![Classic EQ](screens/classic-eq.png) | **Equalizer** Press FX again. Knobs 1–4 adjust low, low mid, high mid and high bands. Each click is 1 dB. Press FX again for MIX. |
| ![Prisma Stage Map](screens/prisma-map.png) | ![Classic Stage Map](screens/classic-map.png) | **Stage Map** HOME from LIST. The dots locate each layer in the stereo and filter field. Turn SELECT to follow a layer. REC opens Scope. |
| ![Prisma static](screens/prisma-static.png) | ![Classic static](screens/classic-static.png) | **Static map** Press SEL to switch between LIVE VIEW and STATIC VIEW. Audio and manual controls continue. |
| ![Prisma Mixer](screens/prisma-mixer.png) | ![Classic Mixer](screens/classic-mixer.png) | **Mixer** HOME from MAP. Watch all six meters. An exclamation mark flags a peak. Tap EDIT to shape the instrument. SEL opens the menu, including Encoder Test. HOME goes back to LIST. |
| ![Prisma levels](screens/prisma-levels.png) | ![Classic levels](screens/classic-levels.png) | **Playback** The meters follow the audio. Choose MIX to see VOLUME for the selected layer. |
| ![Prisma Encoder check](screens/prisma-calibration.png) | ![Classic Encoder check](screens/classic-calibration.png) | **Encoder check** Turn each knob once around to see clicks and peak movement. Read audio time and load protection at the bottom. REC returns to Mixer. |
| ![Prisma Mixer snapshots](screens/prisma-snapshot.png) | ![Classic Mixer snapshots](screens/classic-snapshot.png) | **Mixer snapshots** In MIXER press REC. Turn SELECT to a Store or Recall entry. Confirm with SEL. A snapshot includes active layers, drum mutes, mix, FX and EQ. |

## Arpeggiator

In 1.2.0, SELECT and OCT−/OCT+ also reach Vocal and Sample. Version 1.2.3 replaces ONE SHOT with GATE on these strips. K4 adjusts 5–95% while playing. Use SEL to switch between direct and ARP playback.

| Prisma | Classic | Controls |
| --- | --- | --- |
| ![Prisma ARP on](screens/prisma-performance.png) | ![Classic ARP on](screens/classic-performance.png) | **ARP on** Press ARP once. Hold two or more white keys. Release them to stop. OCT- and OCT+ change layer. PRESETS changes city. Knob 1 order, knob 2 speed, knob 3 octaves, knob 4 note length. In external clock mode start the MIDI transport. |
| ![Prisma chord](screens/prisma-playing.png) | ![Classic chord](screens/classic-playing.png) | **Playing** Colored bars mark held keys. A white bar follows the sounding step. MIDI WAIT indicates a stopped external clock. |
| ![Prisma ARP off](screens/prisma-direct.png) | ![Classic ARP off](screens/classic-direct.png) | **ARP off** Tap the last black key to play directly. Tap it again to arpeggiate. Press ARP to leave the page. The next visit starts with ARP on. |
| ![Prisma ARP shortcuts](screens/prisma-help.png) | ![Classic ARP shortcuts](screens/classic-help.png) | **ARP shortcuts** Hold GLO for half a second on ARP to show the current controls. Release GLO to return. This gesture also works in the other menus. |
| ![Prisma manual scene](screens/prisma-manual-peak.png) | ![Classic manual scene](screens/classic-manual-peak.png) | **Scenes** Black keys 1–4 select the scene manually. Keys 5–10 toggle layers without moving the keyboard focus in ARP. |
| ![Prisma Fill](screens/prisma-fill.png) | ![Classic Fill](screens/classic-fill.png) | **Fill** Turn ALGORITHM for 1–16 steps. REC queues or cancels a fill. Enable Drums first. |

## Sequencer

| Prisma | Classic | Controls |
| --- | --- | --- |
| ![Prisma SEQ](screens/prisma-sequence.png) | ![Classic SEQ](screens/classic-sequence.png) | **SEQ** Tap SEQ. Release the steps and change layers with knob 4, OCT- or OCT+. On Drums, SELECT chooses a lane. Tap a white key to toggle a hit. Hold a step for about 0.3 seconds to edit. REC with no step held undoes one edit. |
| ![Prisma Step marks](screens/prisma-markers.png) | ![Classic Step marks](screens/classic-markers.png) | **Step marks** Look at the first kick. Height or a stripe shows velocity, gaps mark probability, an underline marks a rule and the dot above the column flags a lock. |
| ![Prisma Drum mutes](screens/prisma-drums.png) | ![Classic Drum mutes](screens/classic-drums.png) | **Drum mutes** Black 5–10 toggle Kick, Hat, Open, Clap, Perc and Noise. Hold LFO and tap a lane to solo it. Release LFO and add any other lanes. Black key 11 toggles the mix without affecting the drum lane mutes. |
| ![Prisma Shape](screens/prisma-shape.png) | ![Classic Shape](screens/classic-shape.png) | **Dynamics** Hold a drum step. Knob 1 velocity, knob 2 timing, knob 3 attack, knob 4 release. Press ENVELOPE for rules. |
| ![Prisma Rules](screens/prisma-rules.png) | ![Classic Rules](screens/classic-rules.png) | **Rules** Knob 1 probability, knob 2 bar interval, knob 3 repeats, knob 4 tone. Press ENVELOPE for step effects. |
| ![Prisma Locks](screens/prisma-locks.png) | ![Classic Locks](screens/classic-locks.png) | **Locks** Knob 1 filter, knob 2 resonance, knob 3 reverb, knob 4 delay for this step. Press ENVELOPE for dynamics. REC while holding the step clears the selected edit. |
| ![Prisma Draft](screens/prisma-draft.png) | ![Classic Draft](screens/classic-draft.png) | **New rhythm** With no step held on Drums, turn knob 1 to propose a rhythm. The saved pattern is untouched. |
| ![Prisma Preview](screens/prisma-preview.png) | ![Classic Preview](screens/classic-preview.png) | **Preview** Turn knob 2 clockwise to hear the rhythm. Turn knob 3 clockwise to apply. Turn either counterclockwise to discard. |
| ![Prisma Melodic steps](screens/prisma-melody.png) | ![Classic Melodic steps](screens/classic-melody.png) | **Melodic steps** A dash means AUTO. Select Bass, Pluck, Lead or Sparks. Hold a white step. Knob 1 pitch, knob 2 Auto, Note, Rest or Tie, knob 3 octave, knob 4 reset. REC clears a held edit. |
| ![Prisma Amb](screens/prisma-drone.png) | ![Classic Amb](screens/classic-drone.png) | **Amb** Play white keys to audition the continuous drone. Use SOUND on stage to shape its texture. It has no 16-step note lane. |

## Tone and scale

| Prisma | Classic | Controls |
| --- | --- | --- |
| ![Prisma EDIT](screens/prisma-edit.png) | ![Classic EDIT](screens/classic-edit.png) | **EDIT** Press EDIT + FX. SELECT highlights a row. ALGORITHM changes its mode. Each knob changes its own row. OCT- and OCT+ switch layers. Tap EDIT to exit. |
| ![Prisma Drums](screens/prisma-edit-drums.png) | ![Classic Drums](screens/classic-edit-drums.png) | **Drums** Knob 1 tone, knob 2 decay, knob 3 punch, knob 4 drive. |
| ![Prisma Bass](screens/prisma-edit.png) | ![Classic Bass](screens/classic-edit.png) | **Bass** Knob 1 cutoff, knob 2 resonance, knob 3 envelope depth, knob 4 envelope decay. |
| ![Prisma Amb](screens/prisma-edit-amb.png) | ![Classic Amb](screens/classic-edit-amb.png) | **Amb** Knob 1 cutoff, knob 2 mist, knob 3 drift, knob 4 fade. |
| ![Prisma Pluck](screens/prisma-edit-pluck.png) | ![Classic Pluck](screens/classic-edit-pluck.png) | **Pluck** Knob 1 cutoff, knob 2 resonance, knob 3 decay, knob 4 detune. |
| ![Prisma Lead](screens/prisma-edit-lead.png) | ![Classic Lead](screens/classic-edit-lead.png) | **Lead** Knob 1 cutoff, knob 2 resonance, knob 3 glide, knob 4 ghost rate. |
| ![Prisma Sparks](screens/prisma-edit-sparks.png) | ![Classic Sparks](screens/classic-edit-sparks.png) | **Sparks** Knob 1 cutoff, knob 2 resonance, knob 3 decay, knob 4 sweep. |
| ![Prisma Scale](screens/prisma-scale.png) | ![Classic Scale](screens/classic-scale.png) | **Scale** Press SEL from LIST. SELECT, knob 1 or the first twelve white keys choose the root. ALGORITHM or knob 2 changes major/minor. SEL returns to LIST. |

## Performance tools

| Prisma | Classic | Controls |
| --- | --- | --- |
| ![Prisma Mod Routes](screens/prisma-matrix.png) | ![Classic Mod Routes](screens/classic-matrix.png) | **Routes** Press EDIT + LFO on stage. Use OCT-, OCT+ or PRESETS to pick a layer. SELECT picks one of four routes. Knob 1 source, knob 2 target, knob 3 depth, knob 4 speed. REC advances. HOME exits. |
| ![Prisma Envelope](screens/prisma-contour.png) | ![Classic Envelope](screens/classic-contour.png) | **Envelope** Press EDIT + ENV on stage. OCT- and OCT+ change layers. Knob 1 attack, knob 2 decay, knob 3 sustain, knob 4 release. SELECT shapes the curve. ALGORITHM sets amount. Press SEL to see its active route or link it to Filter in a free slot. |
| ![Prisma Tool picker](screens/prisma-tools.png) | ![Classic Tool picker](screens/classic-tools.png) | **Tool picker** Hold REC for 350 ms, turn SELECT and release REC. Tap REC to advance by one tool. |
| ![Prisma Fine Tune](screens/prisma-tuning.png) | ![Classic Fine Tune](screens/classic-tuning.png) | **Tuning** In SCL press REC. SELECT chooses a pitch class. Turn knob 1 to tune it by up to 50 cents either way. |
| ![Prisma Drum Mutes](screens/prisma-groups.png) | ![Classic Drum Mutes](screens/classic-groups.png) | **Mutes** In drum SEQ hold SEQ and press SEL. SELECT chooses a scene. Turn knob 1 clockwise to store its drum mutes or counterclockwise to clear. Knob 2 recalls the group. |
| ![Prisma Scope](screens/prisma-scope.png) | ![Classic Scope](screens/classic-scope.png) | **Scope** The top trace shows the waveform. The bars show frequency bands and L/R show stereo peaks. RECORD opens Studio. |
| ![Prisma studio](screens/prisma-studio.png) | ![Classic studio](screens/classic-studio.png) | **Studio** Hold FX and turn SELECT to STUDIO. Choose one of fourteen banks with SELECT. The four knobs follow the rows. |
| ![Prisma live](screens/prisma-live.png) | ![Classic live](screens/classic-live.png) | **Levels** Monitor the scene, bar, six layers and playhead. |
| ![Prisma System](screens/prisma-system.png) | ![Classic System](screens/classic-system.png) | **System** Open GLO, select SYSTEM and press OCT+. GLO returns to settings. Check flash identification, audio peaks, late blocks, memory and clock timing. Check the available record count before saving. |

## Cities and storage

| Prisma | Classic | Controls |
| --- | --- | --- |
| ![Prisma Global](screens/prisma-global.png) | ![Classic Global](screens/classic-global.png) | **Global** GLO opens settings. SELECT chooses a row. ALGORITHM changes a value. PRESETS chooses a city. Knobs 3–4 adjust Bass and Lead modes. GLO exits. |
| ![Prisma scroll](screens/prisma-scroll.png) | ![Classic scroll](screens/classic-scroll.png) | **Scroll** Turn the SELECT knob to move through fourteen settings. The track on the right follows the visible rows. |
| ![Prisma Record Monitor](screens/prisma-record-monitor.png) | ![Classic Record Monitor](screens/classic-record-monitor.png) | **Record Monitor** Turn ALGORITHM to OFF to record the keys silently while the mix plays. |
| ![Prisma Advanced](screens/prisma-advanced.png) | ![Classic Advanced](screens/classic-advanced.png) | **Advanced** Hold GLO on a destination for help. Press SEL for the [RC1 restart prompt](advanced.md#rc1-archive). |
| ![Prisma City palette](screens/prisma-palette.png) | ![Classic City palette](screens/classic-palette.png) | **City palette** DEFAULT follows the city. PRESETS chooses a city. ALGORITHM chooses its color. |
| ![Prisma Manual color](screens/prisma-custom.png) | ![Classic Manual color](screens/classic-custom.png) | **Manual color** This example gives Búzios the Guava accent until restart. Select DEFAULT to restore Mint. |
| ![Prisma Reset Cities](screens/prisma-reset.png) | ![Classic Reset Cities](screens/classic-reset.png) | **Reset Cities** ALGORITHM chooses the current city or all cities. All cities removes generated cities but keeps global preferences. **Factory Reset** is the last row of Advanced under Maintenance. Back up first. |
| ![Prisma Review](screens/prisma-review.png) | ![Classic Review](screens/classic-review.png) | **Review** OCT+ opens the prompt for generate, delete or reset. Check the exact target. OCT- cancels. A second OCT+ applies the change. |
| ![Prisma Save](screens/prisma-save.png) | ![Classic Save](screens/classic-save.png) | **Save** Press SAVE. SELECT chooses a row. On the MAIN SAVE row turn ALGORITHM for current city or all cities. PRESETS selects a city. SAVE exits. |
| ![Prisma Return point](screens/prisma-point.png) | ![Classic Return point](screens/classic-point.png) | **City backup** Choose CITY BACKUP. Store a separate copy of the selected city. When available, ALGORITHM selects SAVE, LOAD or DELETE. The city backup is separate from exported JSON. |
| ![Prisma load](screens/prisma-load.png) | ![Classic load](screens/classic-load.png) | **Restore a city** Choose LOAD, check the saved city and review with OCT+. |
| ![Prisma Delete point](screens/prisma-delete.png) | ![Classic Delete point](screens/classic-delete.png) | **Delete backup** CITY BACKUP → DELETE removes only the return point. Check the prompt before confirming. |
| ![Prisma Confirm save](screens/prisma-confirm.png) | ![Classic Confirm save](screens/classic-confirm.png) | **Confirm save** Press OCT+ to review and again to confirm. OCT- cancels. Stop playback and allow the tails to decay. Wait for CITY SAVED or SAVED AND VERIFIED before cycling power. |
| ![Prisma Autosave paused](screens/prisma-paused.png) | ![Classic Autosave paused](screens/classic-paused.png) | **Autosave paused** Saving only one city pauses autosave. Review your other cities and save ALL CITIES to resume. |
| ![Prisma MIDI learn](screens/prisma-learn.png) | ![Classic MIDI learn](screens/classic-learn.png) | **MIDI learn** Open GLO → MIDI LEARN with SEL. Turn SELECT to choose a target. Press SEL and move an external CC knob. SEL cancels learning. ENV clears the selected assignment. |

## Safe boot

![Safe boot](screens/safe.png)

Hold HOME at startup to bypass city loading and block writes. Release HOME at System. Restart normally to leave safe mode. OCT- at power-on is the separate USB rescue path. See [recovery](install.md#recovery).

## Menu help

Hold GLO for 500 ms and release to return. Stage, SEQ and ARP show the eleven black keys and the active knobs 1–4 bank. Other tools pair controls with their actions. The list follows the selected row, held step or active ARP task. A confirmation stays visible until you resolve it.

| Prisma | Classic | Controls |
| --- | --- | --- |
| ![Prisma List](screens/prisma-list-help.png) | ![Classic List](screens/classic-list-help.png) | **List** |
| ![Prisma Map](screens/prisma-map-help.png) | ![Classic Map](screens/classic-map-help.png) | **Map** |
| ![Prisma Mixer](screens/prisma-mixer-help.png) | ![Classic Mixer](screens/classic-mixer-help.png) | **Mixer** |
| ![Prisma Edit](screens/prisma-edit-help.png) | ![Classic Edit](screens/classic-edit-help.png) | **Edit** |
| ![Prisma Sequence](screens/prisma-sequence-help.png) | ![Classic Sequence](screens/classic-sequence-help.png) | **Sequence** |
| ![Prisma Melody](screens/prisma-melody-help.png) | ![Classic Melody](screens/classic-melody-help.png) | **Melody** |
| ![Prisma Drone](screens/prisma-drone-help.png) | ![Classic Drone](screens/classic-drone-help.png) | **Drone** |
| ![Prisma Scale](screens/prisma-scale-help.png) | ![Classic Scale](screens/classic-scale-help.png) | **Scale** |
| ![Prisma Global](screens/prisma-global-help.png) | ![Classic Global](screens/classic-global-help.png) | **Global** |
| ![Prisma Save](screens/prisma-save-help.png) | ![Classic Save](screens/classic-save-help.png) | **Save** |
| ![Prisma Mod Routes](screens/prisma-matrix-help.png) | ![Classic Mod Routes](screens/classic-matrix-help.png) | **Routes** |
| ![Prisma Envelope](screens/prisma-contour-help.png) | ![Classic Envelope](screens/classic-contour-help.png) | **Envelope** |
| ![Prisma Fine Tune](screens/prisma-tuning-help.png) | ![Classic Fine Tune](screens/classic-tuning-help.png) | **Tuning** |
| ![Prisma Drum Mutes](screens/prisma-groups-help.png) | ![Classic Drum Mutes](screens/classic-groups-help.png) | **Mutes** |
| ![Prisma Scope](screens/prisma-scope-help.png) | ![Classic Scope](screens/classic-scope-help.png) | **Scope** |
| ![Prisma studio-help](screens/prisma-studio-help.png) | ![Classic studio-help](screens/classic-studio-help.png) | **Studio** |
| ![Prisma live-help](screens/prisma-live-help.png) | ![Classic live-help](screens/classic-live-help.png) | **Levels** |
| ![Prisma System](screens/prisma-system-help.png) | ![Classic System](screens/classic-system-help.png) | **System** |

## City Designer

![Bass steps and four sound control banks](screens/designer.png)

Choose a layer, change its sound and export a JSON backup. See [City Designer and USB transfer](backup.md).

[All controls](controls.md) · [Playing live](performance.md) · [Modulation and measurements](lab.md) · [Documentation](README.md)

MDMA by [mdmarinato](https://github.com/mdmarinato)
