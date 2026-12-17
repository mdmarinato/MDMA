# FM-1 visual guide · MDMA 0.8.1

Each row pairs the same 240 × 240 emulator screen in Prisma and Classic. **Hold EDIT for half a second** for the current controls, then release to return. Tap EDIT briefly to edit the sound. Count black and white keys separately from the left. ALGO stands for ALGORITHM. SELECT is the encoder. SEL is the button.

[Startup](#startup) · [Playing live](#playing-live) · [Arpeggiator](#arpeggiator) · [Sequencer](#sequencer) · [Tone and scale](#tone-and-scale) · [Performance tools](#performance-tools) · [Cities and storage](#cities-and-storage) · [Safe boot](#safe-boot) · [Menu help](#menu-help) · [City Designer](#city-designer)


## Startup

![MDMA startup in FM-1 Emu](screens/boot.gif)

The silent animation plays once for 1.2 seconds. A key, button or encoder skips it and still performs its normal action. Hold HOME at power-on for [safe boot](#safe-boot).

## Playing live

| Prisma | Classic | Controls |
| --- | --- | --- |
| ![Prisma LIST](screens/prisma-home.png) | ![Classic LIST](screens/classic-home.png) | **LIST** The title shows the selected scene. HOME cycles through three stage views. SELECT highlights a layer. PRESETS changes city. Hold REC for 600 ms to switch skins. Turn ALGORITHM to choose a variation. K1–4 adjust volume, pan, filter and resonance. |
| ![Prisma Ibiza](screens/prisma-ibiza.png) | ![Classic Ibiza](screens/classic-ibiza.png) | **Ibiza** Turn PRESETS one click clockwise from Búzios. AUTO selects Lilac. |
| ![Prisma Rio](screens/prisma-rio.png) | ![Classic Rio](screens/classic-rio.png) | **Rio** One more click selects Rio with the Guava accent. |
| ![Prisma Generated city](screens/prisma-generated.png) | ![Classic Generated city](screens/classic-generated.png) | **Generated city** Generate a city in GLO. Both captures show the same recipe and its automatic color. |
| ![Prisma Layer switches](screens/prisma-list.png) | ![Classic Layer switches](screens/classic-list.png) | **Layer switches** Count black keys from the left. Keys 1–4 select Intro, Groove, Tension or Peak. Keys 5–10 switch Drums, Bass, Amb, Pluck, Lead and Sparks. Key 11 silences or recalls the mix. The LED and display follow scene taps immediately. The last choice takes effect at the next bar. |
| ![Prisma FX](screens/prisma-fx.png) | ![Classic FX](screens/classic-fx.png) | **FX** Press FX once from MIX. K1 reverb, K2 delay, K3 phaser, K4 saturation. Hold LFO for solo or ENV to mute the selected layer. |
| ![Prisma EQ](screens/prisma-eq.png) | ![Classic EQ](screens/classic-eq.png) | **EQ** Press FX again. K1–4 adjust low, low mid, high mid and high bands. Each click is 1 dB. Press FX again for MIX. |
| ![Prisma Stage Map](screens/prisma-map.png) | ![Classic Stage Map](screens/classic-map.png) | **Stage Map** HOME from LIST. The dots locate each layer in the stereo and filter field. Turn SELECT to follow a layer. REC opens Scope. |
| ![Prisma Mixer](screens/prisma-mixer.png) | ![Classic Mixer](screens/classic-mixer.png) | **Mixer** HOME from MAP. Watch all six meters. An exclamation mark flags a peak. REC opens diagnostics. HOME goes back to LIST. |
| ![Prisma levels](screens/prisma-levels.png) | ![Classic levels](screens/classic-levels.png) | **Playback** The meters follow the audio. Choose MIX to see VOL for the selected layer. |
| ![Prisma Encoder check](screens/prisma-calibration.png) | ![Classic Encoder check](screens/classic-calibration.png) | **Encoder check** Turn each knob once around to see clicks and peak movement. Read audio time and load protection at the bottom. REC returns to Mixer. |

## Arpeggiator

| Prisma | Classic | Controls |
| --- | --- | --- |
| ![Prisma ARP on](screens/prisma-performance.png) | ![Classic ARP on](screens/classic-performance.png) | **ARP on** Press ARP once. Hold two or more white keys. Release them to stop. PRESETS changes sound. K1 order, K2 speed, K3 octaves, K4 note length. In external clock mode start the MIDI transport. |
| ![Prisma chord](screens/prisma-playing.png) | ![Classic chord](screens/classic-playing.png) | **Playing** Colored bars mark held keys. A white bar follows the sounding step. MIDI WAIT indicates a stopped external clock. |
| ![Prisma ARP off](screens/prisma-direct.png) | ![Classic ARP off](screens/classic-direct.png) | **ARP off** Tap the last black key to play directly. Tap it again to arpeggiate. Press ARP to leave the page. The next visit starts with ARP on. |
| ![Prisma ARP shortcuts](screens/prisma-help.png) | ![Classic ARP shortcuts](screens/classic-help.png) | **ARP shortcuts** Hold EDIT for half a second on ARP to show the current controls. Release EDIT to return. This gesture also works in the other menus. |
| ![Prisma Scene chain](screens/prisma-chain.png) | ![Classic Scene chain](screens/classic-chain.png) | **Scene chain** Black 1–4 append a scene while stopped. Each entry plays for one bar. Key 10 starts or stops the chain. Key 9 clears it. LFO undoes the last chain edit. |
| ![Prisma Mixer snapshots](screens/prisma-snapshot.png) | ![Classic Mixer snapshots](screens/classic-snapshot.png) | **Mixer snapshots** Black 5 and 6 store the mix in A and B. Keys 7 and 8 recall A and B. A snapshot includes active layers, drum mutes, mix, FX and EQ. |
| ![Prisma Fill](screens/prisma-fill.png) | ![Classic Fill](screens/classic-fill.png) | **Fill** Turn ALGORITHM for 1–16 steps. REC queues or cancels a fill. Enable Drums first. |
| ![Prisma MIDI learn](screens/prisma-learn.png) | ![Classic MIDI learn](screens/classic-learn.png) | **MIDI learn** Turn SELECT to choose a target. Press SEL and move an external CC knob. SEL cancels learning. ENV clears the selected assignment. |

## Sequencer

| Prisma | Classic | Controls |
| --- | --- | --- |
| ![Prisma SEQ](screens/prisma-sequence.png) | ![Classic SEQ](screens/classic-sequence.png) | **SEQ** Tap SEQ. With no step held, K4 or OCT−/+ changes layer. On Drums, SELECT chooses a lane. Tap a white key to toggle a hit. Hold a step for about 0.3 seconds to edit. REC with no step held undoes one edit. |
| ![Prisma Step marks](screens/prisma-markers.png) | ![Classic Step marks](screens/classic-markers.png) | **Step marks** Look at the first kick. Height or a stripe shows velocity, gaps mark probability, an underline marks a rule and the dot above the column flags a lock. |
| ![Prisma Drum mutes](screens/prisma-drums.png) | ![Classic Drum mutes](screens/classic-drums.png) | **Drum mutes** Black 5–10 toggle Kick, Hat, Open, Clap, Perc and Noise. Hold LFO and tap a lane to solo it. Release LFO and add any other lanes. Black 11 restores all six. |
| ![Prisma Shape](screens/prisma-shape.png) | ![Classic Shape](screens/classic-shape.png) | **Shape** Hold a drum step. K1 velocity, K2 timing, K3 attack, K4 release. Press ENV for Rules. |
| ![Prisma Rules](screens/prisma-rules.png) | ![Classic Rules](screens/classic-rules.png) | **Rules** K1 probability, K2 bar interval, K3 repeats, K4 tone. Press ENV for Locks. |
| ![Prisma Locks](screens/prisma-locks.png) | ![Classic Locks](screens/classic-locks.png) | **Locks** K1 filter, K2 resonance, K3 reverb, K4 delay for this step. Press ENV for Shape. REC while holding the step clears the selected edit. |
| ![Prisma Draft](screens/prisma-draft.png) | ![Classic Draft](screens/classic-draft.png) | **Draft** With no key held on Drums, turn K1 to propose changes to Hat and Perc. The saved pattern is untouched. |
| ![Prisma Preview](screens/prisma-preview.png) | ![Classic Preview](screens/classic-preview.png) | **Preview** Turn K2 clockwise to hear the draft. Turn K3 clockwise to apply. Turn either counterclockwise to discard. |
| ![Prisma Melodic steps](screens/prisma-melody.png) | ![Classic Melodic steps](screens/classic-melody.png) | **Melodic steps** A dash means AUTO. Select Bass, Pluck, Lead or Sparks. Hold a white step. K1 pitch, K2 Auto, Note, Rest or Tie, K3 octave, K4 reset. REC clears a held edit. |
| ![Prisma Amb](screens/prisma-drone.png) | ![Classic Amb](screens/classic-drone.png) | **Amb** Play white keys to audition the continuous drone. Tap EDIT to shape its texture. It has no 16-step note lane. |

## Tone and scale

| Prisma | Classic | Controls |
| --- | --- | --- |
| ![Prisma EDIT](screens/prisma-edit.png) | ![Classic EDIT](screens/classic-edit.png) | **EDIT** Tap EDIT. SELECT highlights a row. ALGORITHM changes its mode. Each knob changes its own row. OCT− and OCT+ switch layers. Tap EDIT to exit. |
| ![Prisma Drums](screens/prisma-edit-drums.png) | ![Classic Drums](screens/classic-edit-drums.png) | **Drums** K1 tone, K2 decay, K3 punch, K4 drive. |
| ![Prisma Bass](screens/prisma-edit.png) | ![Classic Bass](screens/classic-edit.png) | **Bass** K1 cutoff, K2 resonance, K3 envelope depth, K4 envelope decay. |
| ![Prisma Amb](screens/prisma-edit-amb.png) | ![Classic Amb](screens/classic-edit-amb.png) | **Amb** K1 cutoff, K2 mist, K3 drift, K4 fade. |
| ![Prisma Pluck](screens/prisma-edit-pluck.png) | ![Classic Pluck](screens/classic-edit-pluck.png) | **Pluck** K1 cutoff, K2 resonance, K3 decay, K4 detune. |
| ![Prisma Lead](screens/prisma-edit-lead.png) | ![Classic Lead](screens/classic-edit-lead.png) | **Lead** K1 cutoff, K2 resonance, K3 glide, K4 ghost rate. |
| ![Prisma Sparks](screens/prisma-edit-sparks.png) | ![Classic Sparks](screens/classic-edit-sparks.png) | **Sparks** K1 cutoff, K2 resonance, K3 decay, K4 sweep. |
| ![Prisma Scale](screens/prisma-scale.png) | ![Classic Scale](screens/classic-scale.png) | **Scale** Press SEL outside ARP. SELECT, K1 or the first twelve white keys choose the root. ALGORITHM or K2 changes major/minor. SEL returns to LIST. |

## Performance tools

| Prisma | Classic | Controls |
| --- | --- | --- |
| ![Prisma Mod Routes](screens/prisma-matrix.png) | ![Classic Mod Routes](screens/classic-matrix.png) | **Mod Routes** Tap EDIT, release it and press REC. OCT−/+ or PRESETS picks a layer. SELECT picks one of four routes. K1 source, K2 target, K3 depth, K4 speed. REC advances. HOME exits. |
| ![Prisma Envelope](screens/prisma-contour.png) | ![Classic Envelope](screens/classic-contour.png) | **Envelope** OCT−/+ changes layers. K1 attack, K2 decay, K3 sustain, K4 release. SELECT shapes the curve. ALGORITHM sets amount. Choose ENV in Mod Routes to hear it. |
| ![Prisma Tool picker](screens/prisma-tools.png) | ![Classic Tool picker](screens/classic-tools.png) | **Tool picker** Hold REC for 350 ms, turn SELECT and release REC. Tap REC to advance by one tool. |
| ![Prisma Fine Tune](screens/prisma-tuning.png) | ![Classic Fine Tune](screens/classic-tuning.png) | **Fine Tune** SELECT chooses a pitch class. Turn K1 to tune it by up to 50 cents either way. |
| ![Prisma Drum Mutes](screens/prisma-groups.png) | ![Classic Drum Mutes](screens/classic-groups.png) | **Drum Mutes** SELECT chooses a scene. Turn K1 clockwise to store its drum mutes or counterclockwise to clear. K2 recalls the group. |
| ![Prisma Scope](screens/prisma-scope.png) | ![Classic Scope](screens/classic-scope.png) | **Scope** The top trace shows the waveform. The bars show frequency bands and L/R show stereo peaks. REC returns to Mod Routes. |
| ![Prisma System](screens/prisma-system.png) | ![Classic System](screens/classic-system.png) | **System** Open GLO, select SYSTEM and press OCT+. GLO returns to settings. Check flash identification, audio peaks, late blocks, memory and clock timing. K1 enables 48 additional session records. These disappear at restart. |

## Cities and storage

| Prisma | Classic | Controls |
| --- | --- | --- |
| ![Prisma Global](screens/prisma-global.png) | ![Classic Global](screens/classic-global.png) | **Global** GLO opens settings. SELECT chooses a row. ALGORITHM changes a value. PRESETS chooses a city. K1–4 adjust BPM release, swing, Bass and Lead modes. GLO exits. |
| ![Prisma City palette](screens/prisma-palette.png) | ![Classic City palette](screens/classic-palette.png) | **City palette** AUTO follows the city. PRESETS chooses a city. ALGORITHM chooses its color. |
| ![Prisma Manual color](screens/prisma-custom.png) | ![Classic Manual color](screens/classic-custom.png) | **Manual color** This example gives Búzios the Guava accent until restart. Select AUTO to restore Mint. |
| ![Prisma Factory reset](screens/prisma-reset.png) | ![Classic Factory reset](screens/classic-reset.png) | **Factory reset** Select FACTORY RESET. ALGORITHM chooses the current city or all cities. All cities removes generated cities. Back up first. |
| ![Prisma Review](screens/prisma-review.png) | ![Classic Review](screens/classic-review.png) | **Review** OCT+ opens the prompt for generate, delete or reset. Check the exact target. OCT− cancels. A second OCT+ applies the change. |
| ![Prisma Save](screens/prisma-save.png) | ![Classic Save](screens/classic-save.png) | **Save** Press SAVE. SELECT chooses a row. On the SAVE row turn ALGORITHM for current city or all cities. PRESETS selects a city. SAVE exits. |
| ![Prisma Return point](screens/prisma-point.png) | ![Classic Return point](screens/classic-point.png) | **Return point** Choose POINT. Store a separate copy of the selected city. When available, ALGORITHM switches between saving and loading. POINT is separate from exported JSON. |
| ![Prisma Delete point](screens/prisma-delete.png) | ![Classic Delete point](screens/classic-delete.png) | **Delete point** DELETE POINT removes only the return point. Check the prompt before confirming. |
| ![Prisma Confirm save](screens/prisma-confirm.png) | ![Classic Confirm save](screens/classic-confirm.png) | **Confirm save** Press OCT+ to review and again to confirm. OCT− cancels. Stop playback and allow the tails to decay. Wait for CITY SAVED or SAVED AND VERIFIED before cycling power. |
| ![Prisma Autosave paused](screens/prisma-paused.png) | ![Classic Autosave paused](screens/classic-paused.png) | **Autosave paused** Saving only one city pauses autosave. Review your other cities and save ALL CITIES to resume. |

## Safe boot

![Safe boot](screens/safe.png)

Hold HOME at startup to bypass city loading and block writes. Release HOME at System. Restart normally to leave safe mode. OCT− at power-on is the separate USB rescue path. See [recovery](install.md#recovery).

## Menu help

Hold EDIT for 500 ms and release to return. Stage, SEQ and ARP show the eleven black keys and the active K1–4 bank. Other tools pair controls with their actions. The list follows the selected row, held step or active ARP task. A confirmation stays visible until you resolve it.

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
| ![Prisma Mod Routes](screens/prisma-matrix-help.png) | ![Classic Mod Routes](screens/classic-matrix-help.png) | **Mod Routes** |
| ![Prisma Envelope](screens/prisma-contour-help.png) | ![Classic Envelope](screens/classic-contour-help.png) | **Envelope** |
| ![Prisma Fine Tune](screens/prisma-tuning-help.png) | ![Classic Fine Tune](screens/classic-tuning-help.png) | **Fine Tune** |
| ![Prisma Drum Mutes](screens/prisma-groups-help.png) | ![Classic Drum Mutes](screens/classic-groups-help.png) | **Drum Mutes** |
| ![Prisma Scope](screens/prisma-scope-help.png) | ![Classic Scope](screens/classic-scope-help.png) | **Scope** |
| ![Prisma System](screens/prisma-system-help.png) | ![Classic System](screens/classic-system-help.png) | **System** |

## City Designer

![Bass steps and four sound control banks](screens/designer.png)

Choose a layer, change its sound and export a JSON backup. See [City Designer and USB transfer](backup.md).

[All controls](controls.md) · [Playing live](performance.md) · [Modulation and measurements](lab.md) · [Documentation](README.md)

MDMA by [mdmarinato](https://github.com/mdmarinato)
