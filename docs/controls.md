# FM-1 controls · 0.9.9

Original 0.9.9 guide with later control notes; use the current release notes for version-specific changes.

[Current release · MDMA 1.2.7](https://github.com/mdmarinato/MDMA/releases/tag/v1.2.7) · [Changes](../CHANGELOG.md) · [Current City Designer](https://github.com/mdmarinato/MDMA/releases/download/v1.2.7/MDMA-City-Designer-1.2.7.html) · [Verification](qualification.md)

[Sampler, granular, Scenes and Wi-Fi backups](creative-tools.md) · [Favorites and automatic retries](stations.md).

[Screens](screens.md) · [Performance and MIDI](performance.md) · [Projects and rollback](production.md)

Use the controls for the installed version. [0.8.5](https://github.com/mdmarinato/MDMA/blob/v0.8.5/docs/controls.md) has no Advanced menu. [0.8.6-rc1](https://github.com/mdmarinato/MDMA/blob/f4600c1ff6d4d15b9d20ac9c9f1c2f13e5738cf8/docs/controls.md) uses a restart prompt. In 0.9.9 the sections open directly.

## City Designer drum grid

In the [development editor](backup.html), focus a drum step and use the arrow keys to move between steps and lanes. Home and End jump to the first and last step in the current lane. Space toggles the focused hit. Lane names stay visible as you scroll horizontally.

For the published editor, [verify the release filename and checksum](install.md#verify-city-designer). The 1.0.0 label in the editor header does not identify the firmware package.

## Play, shape and mix

The common header pairs play or pause with a 16-step strip in four beats. Follow the bright step in LIST, MAP, the menus and Help. The boot animation, fault report and idle logo have their own layouts.

White keys play the selected instrument in Global and Advanced. In Global the highest white key pauses or restores the layer mix. Scale, ARP, note entry and Sampler STEPS keep their assigned key functions. During a flash write, wait for saving to finish. On Vocal, a key triggers pitched speech.

LIST ends with two [session layers](creative-tools.md). When SAMPLE has no take, SEL opens Radio and EDIT or REC opens Capture directly. Choose a capture type, then REC to record. With a clip loaded, REC goes straight to CAPTURE. On VOCAL, EDIT or REC opens the phrase editor. To use the regular instrument recording gesture, select one of the six instrument rows first.

Start in LIST with the layers off. Press PLAY/STOP for drums and bass. Turn SELECT to choose a layer and play the white keys. Use MASTER for overall volume.

**Hold GLO for half a second** to see the controls for the current page. Release to return. A short press opens or closes Global. To go straight to Advanced from LIST or Global, tap **GLO** twice quickly. Start the second tap within 330 ms of releasing the first. Turning SELECT between taps cancels the shortcut. Finish any confirmation first. **Hold GLO** and tap **HOME** for Radio, **FX** for Wi-Fi or **SEL** for Bluetooth. These shortcuts open the corresponding settings without starting the service. They are unavailable during a confirmation or Vocal text entry. Turn the **SELECT** encoder. Press the separate **SEL** button. The four knobs are **KNOB1** through **KNOB4**.

| In LIST, MAP or MIXER | What you hear or see |
| --- | --- |
| Tap EDIT | Shape the selected layer with the four SOUND knobs. Tap again to recover the previous bank. |
| Hold FX for 250 ms and turn knobs 1–4 | LIVE MASTER FX changes Tone, Echo, Space and Drive across all eight layers. Release FX to return smoothly. |
| Tap FX | Cycle MIX, FX and EQ. |
| Double-tap FX within 300 ms | Open TOOLS. OCT- returns to the stage. |
| Hold FX and turn SELECT | Choose a bank, including SOUND, ENV, LFO, COLOR or STUDIO. Release FX to enter it. |
| Tap ENV or LFO | Open the compact envelope or modulation controls. ENV stays labeled ENV even with no route. Opening it leaves the sound unchanged. Tap again to go back. In LFO, ALGORITHM selects slot A–D. |
| Hold ENV or LFO | Mute or solo the selected layer after 220 ms. Release to restore the mix. |
| EDIT + FX | Open detailed EDIT. Press SEL there for the layer envelope or REC for the performance tools. Tap EDIT to return to the stage. |
| EDIT + ENV or EDIT + LFO | Open the full envelope or modulation routes. In ENVELOPE, SEL shows the existing route or links to Filter in a free slot. |

EDIT + ENV opens the full envelope for all eight LIST rows. On VOCAL and SAMPLE, K1–K4 change amplitude ADSR directly. SEL or ENV returns to the strip. The synth routing matrix applies to DRUMS through SPARKS. On VOCAL, EDIT opens the text editor. On a recorded SAMPLE, EDIT opens the clip editor. Holding EDIT alone does not launch a mix effect. Holding REC does not switch skins.

## Record into the pattern

In LIST, start playback and wait for the current bar. Select a layer and tap REC. Play white keys. **OCT+ keeps the take. OCT- or REC cancels it.** Leaving LIST, stopping playback or changing the city, scene, selected layer, source or variation also discards an unconfirmed take. To undo after keeping, open SEQ, release all steps and press REC. SEL redoes it.

**Record without hearing the keys.** Before recording, open GLO, select RECORD MONITOR and turn ALGORITHM to OFF. Return to LIST, start playback and tap REC. The pattern keeps playing while the white keys write steps silently. OCT+ keeps the take. OCT- or REC cancels it. Local key sound returns immediately for new presses. MIDI output remains active, so an external instrument may still sound. ON is the default when no valid preference is stored. Once saved, OFF persists after restart.

The take overlays the current 16 steps. The keys repeat the six drum lanes in order. Multiple drums can land on one step. On Bass, Pluck, Lead and Sparks the last press on a step wins. Existing steps elsewhere stay in place. The keyboard records note starts only. Audio, note lengths, knob movements and the AMB drone stay out of the take. A full pattern store leaves the original intact. Use SAVE for a verified copy on flash.

## Shortcuts

| Where | Gesture | Result |
| --- | --- | --- |
| LIST | SEL then REC | Open the scale page, then fine tuning. |
| MAP | SEL | Switch between STATIC VIEW and LIVE VIEW. Audio continues. Tap REC for Scope. |
| MIXER | SEL | Choose Levels, Scope, Space / FX, mix A/B or Encoder Test. Turn SELECT, confirm with OCT+ or return with OCT-. |
| MIXER | REC | Open the menu at STORE MIX A. OCT+ stores or replaces the selected slot. REC or OCT− leaves the menu. |
| Performance tools | Hold REC and turn SELECT | Release to choose a [tool](lab.md). Tap REC to advance one tool. |
| SEQ on DRUMS | Hold SEQ and tap SEL | Mute groups. Finish any proposed rhythm first. |
| SEQ | Hold SEQ and tap OCT- or OCT+ | Copy or paste. With all steps released, REC undoes and SEL redoes. |
| GLO | Choose MIDI LEARN, press OCT+ | Turn SELECT to choose a target. Press OCT+ to arm it. Move one MIDI controller. OCT- cancels or goes back. ENV clears the assignment. |

## Stage views and keyboard

HOME cycles through **LIST → MAP → MIXER → LIST**. From another page, HOME returns to LIST. Turn SELECT in any stage view to choose a layer while the groove plays. Look for the selection marker at the bottom left of LIST or the top left of MAP and MIXER.

| Control | Action |
| --- | --- |
| Black keys 1–4, from the left | Select INTRO, GROOVE, TENSION or PEAK for the current city’s drum scene. The LED and LIST follow the key immediately. Playback takes the last selection at the next bar. ARP uses the same four choices. |
| Black keys 5–10 | Toggle DRUMS, BASS, AMB, PLUCK, LEAD and SPARKS, in that order. In LIST, MAP and MIXER, the key also selects that layer. After OP11 is OFF, pressing a nonzero-volume layer key starts only that synth layer; further layer keys toggle normally. Vocal and Sample stay muted until an explicit OP11 recall; their transport is unchanged. In EDIT, the selected layer stays in focus. ARP keeps the selected instrument. Drum SEQ uses these keys for lane mutes. |
| Black key 11 | Mute or recall the mix, including Vocal and Sample, without changing the saved drum lane mutes. The action is the same in LIST, drum SEQ and ARP. After starting one synth directly from OFF, OP11 indicates the active synth mix; press it to mute that mix, then press again to recall it and unmute Vocal and Sample. Layers at zero volume stay silent. Use SEL to enable or disable ARP. |
| White keys | Play the selected layer in the city's scale. In SCL they select the root note. In SEQ they edit steps except on AMB, where they play the drone. |
| PLAY/STOP | Stop both DRUMS and BASS if either is on. If both are off, start both, subject to their volumes and external clock. The selected row makes no difference. While OP11 is off, PLAY changes what will return when OP11 is pressed again. Use SEL to control Vocal or Sample. |
| PRESETS | Choose a city. During playback **NEXT > city** shows the destination until the next bar, even if you change pages. Turn back to the active city to cancel. In GLO and SAVE the selection takes effect immediately. |
| ALGORITHM | Cycle through eight variations of the selected layer on stage outside LFO or in SEQ. |
| Hold EDIT and turn PRESETS | On stage, borrow the selected layer from another city. Hold EDIT briefly before turning. |
| LFO / ENV | On stage, hold LFO to solo the selected layer or ENV to mute it. Release to return to the mix you had before holding the button. |
| OCT- / OCT+ | In EDIT, the SOUND bank, ARP, ROUTES, ENVELOPE, TUNING, MUTES and SEQ, step through layers in LIST order. In SEQ release the step first. On other stage banks or in SCL, tap to change tempo by 1 BPM. Hold to sweep toward 60 or 240 BPM. BPM RELEASE in TOOLS → Tempo determines what happens on release. |
| REC | In LIST, tap during playback to record or cancel a take. In MIXER, tap for mix A/B. |
| ARP | Open [ARP](screens.md#arpeggiator) ready to play. Hold white keys. Release them to stop, or press ARP again to exit. |

## MIX, FX and EQ

On stage, press FX to cycle through the three banks in the current view. From SOUND, FX selects effects. HOME keeps the bank between stage views. In EDIT, FX goes to MIXER with MIX selected.

| Bank | Knob 1 | Knob 2 | Knob 3 | Knob 4 |
| --- | --- | --- | --- | --- |
| MIX | Volume | Pan | Filter | Resonance |
| FX | Reverb | Delay | Phaser | Drive |
| EQ | Low | Low mid | High mid | High |

In MIX and FX, a slow click moves one unit. Fast turns build up to ten units per click. Reversing direction or changing banks resets acceleration. EQ moves in 1 dB steps from −9 to +6 dB. To check the low end of BASS, hold LFO as you adjust LO, then release to hear it with the drums.

**Check audio load.** Choose MIXER → SEL → ENCODER TEST → OCT+ to reset the peak timer and measure movement. OCT− returns to MIX.MENU; REC or SEL returns directly to the mixer. [Processing under pressure](lab.md#processing-under-pressure)

## EDIT · tone controls

In EDIT and ROUTES, OCT- and OCT+ cycle through **DRUMS → BASS → AMB → PLUCK → LEAD → SPARKS → VOCAL → SAMPLE**. In 1.2.3 each session row has a knob number, large value and bar with a zero mark for signed EQ. Session EDIT exposes Vocal pitch, speed, clarity and level or Sample level, tone and low/high EQ. EDIT + LFO opens the session amplitude routes. SELECT chooses A–D and K1–K4 change shape, phase, depth and rate. TUNING and MUTES keep the synth selection. The layer name appears beside the city unless a city change is queued. The selected slot, pitch class, mute group and tempo stay in place. Tuning affects all pitched layers, mute groups affect the drum lanes and Scope displays the full mix.

Press EDIT + FX on stage to open the parameters. Tap EDIT to return to the previous view. Use OCT- or OCT+ to switch layers. Each knob adjusts one row. Turn SELECT to highlight a row and ALGORITHM to switch its mode. You can also hold EDIT and turn SELECT to switch layers.

| Layer | Knob 1 | Knob 2 | Knob 3 | Knob 4 |
| --- | --- | --- | --- | --- |
| DRUMS | TONE | DECAY · duration | PUNCH · attack | DRIVE · distortion |
| BASS | CUTOFF · filter cutoff | Resonance | ENVELOPE AMOUNT · envelope depth | ENVELOPE DECAY · envelope decay |
| AMB | CUTOFF | MIST · texture | DRIFT · movement | FADE · transition |
| PLUCK | CUTOFF | RESONANCE | DECAY | DETUNE |
| LEAD | CUTOFF | RESONANCE | GLIDE · slide between notes | GHOST RATE · ghost speed |
| SPARKS | CUTOFF | RESONANCE | DECAY | SWEEP |

### MIX.MENU

From MIXER, press SEL. Choose a row with SELECT and open it with OCT+. Use OCT− to return from LEVELS, SCOPE, SPACE / FX or ENCODER TEST to the same row in MIX.MENU; OCT− again returns to MIXER. STORE and RECALL act in the menu without opening a page.

- **LEVELS** lists the eight LIST strips in order. **SCOPE** shows the full-mix waveform, spectrum and stereo peaks. Turn SELECT to inspect the peak meter for one of the eight strips without soloing it or replacing the full-mix trace.
- **SPACE / FX** opens the shared Space bank. In the dedicated Layer Mixer, Layer EQ and Layer FX pages, SELECT or ALGORITHM cycles all eight layers. This does not change PUNCH, LOOP or BEAT; set those on the corresponding LIST strip.
- **STORE / RECALL A and B** hold mixer, EQ and FX settings for all eight strips in RAM, plus the instrument layers' on/off mask and the drum lane mutes. Does not copy captured audio, Vocal text, steps, modulation or playback modes. Power-off clears both slots.

## SEQ · steps and fills

**Mute any drum.** Open SEQ on DRUMS. Tap black keys **5–10** for KICK, HAT, OPEN, CLAP, PERC and NOISE. Hold LFO and tap a key to isolate one lane. Release LFO and tap other keys to add them. Black key 11 is the mix toggle and does not change those lane mutes.

[Step rules, locks and the melodic sequencer](performance.md#edit-a-drum-step)

- **Queue a live fill.** With DRUMS playing in LIST, MAP or MIXER, hold SEQ for about 0.35 seconds. FILL QUEUED means the fill is queued. Hold again before it starts to cancel. FILL appears while it plays.
- **Change the SEQ strip.** Hold SEQ and turn SELECT to move through all eight LIST rows. When browsing past SPARKS, SELECT, K4 and OCT−/OCT+ keep moving across Vocal and Sample. Press SEL for step editing or capture, or SEQ to return to LIST. SELECT alone still chooses a drum lane or a step in a session pattern. VOCAL uses word steps in BEAT. SAMPLE uses the take's step editor or shows Capture if empty.
- **Open the grid.** Tap SEQ. With no step held, OCT-, OCT+ or knob 4 selects the layer. SEQ remembers its own layer independently of EDIT. In DRUMS, SELECT chooses KICK, HAT, OPEN, CLAP, PERC or NOISE. When a layer other than DRUMS is selected, turn SELECT to choose another layer. Tap SEQ to leave.
- **Edit a drum step.** The 16 white keys correspond to the 16 steps. Tap a key to toggle its step in the selected lane. The first bank lists velocity, timing, attack and release. Hold a step for about 0.3 seconds and turn knobs 1–4 to adjust velocity, timing offset, attack or release. Press ENVELOPE for rules and again for step effects. Editing an inactive step turns it on.
- **Try a variation.** On DRUMS with the steps released, turn knob 1 to generate a rhythm. Turn knob 2 right to listen, knob 3 right to apply or either left to cancel. Leaving SEQ also cancels. Tap steps to revise proposed hits. Apply before editing velocity, rules or locks. REC undoes an applied rhythm. If DRUMS is off, listening brings it in for two bars, then leaves the rhythm pending. Existing lane mutes still apply. With external sync, send MIDI Start and clock.

**Grid marks.** Prisma and Fractal vary the height of edited hits. Classic adds a velocity stripe. Broken hits show reduced probability, a short underline marks intervals or repeats, and a dot above the column marks a lock. Hold the step to check its values.

## SCL · scale

From LIST, press SEL to open SCALE. Turn the SELECT encoder or knob 1 to choose the root note. The first 12 white keys also select the 12 roots, starting at A. ALGORITHM or knob 2 switches between major and minor. Press SEL again to return to LIST.

**ARP and full ENV.** After SPARKS, both pages continue through VOCAL and SAMPLE before wrapping to DRUMS. Use OCT−/OCT+ on either page, SELECT in ARP or PRESETS in full ENV. ARP starts enabled for a loaded take and for Vocal. Hold white keys to play. Each Vocal hit triggers a pitched word. Each Sample hit retriggers a short or bar take at the selected pitch, up to one octave either way. In 1.2.3, K1 sets order, K2 rate, K3 octaves and K4 gate (5–95% of the step). The shared gate limits each ARP hit to its natural duration or the gate time, whichever comes first. Direct mode keeps one-shots. A running LOOP restarts on key release and Vocal BEAT yields to the held notes. Opening ARP alone keeps playback running. Record an empty Sample first and finish an active capture before playing it.

**Session layers in LIST, MAP and MIXER.** Turn SELECT past SPARKS to reach VOCAL and SAMPLE, then DRUMS. HOME keeps the layer selected. All eight MIX strips use VOLUME, PAN, FILTER and RESONANCE in that order. ENV keeps the envelope bank selected when crossing between synth and session strips. SOUND keeps the voice or clip controls separate from the output strip. In MAP and MIXER, SEL and REC keep their view shortcuts. Tap FX to cycle MIX → FX → EQ without leaving LIST. The playback mode is shown separately. On an empty SAMPLE in LIST, SEL opens Radio and REC opens Capture. See [Sample and Vocal](creative-tools.md).

## GLO · global settings and city management

The 14 panel buttons have a faint backlight. GLO brightens in Global, Advanced, MIDI Learn, System and Help. FX lights in Advanced FX and EQ. PLAY lights while Drums or Bass is running. The OCT lights follow the buttons while pressed. The raised keys keep separate scene and layer indicators.

Press GLO to open or close the page. Turn SELECT to scroll through Global settings. The struck-through city name is a scope cue, not a lock: PRESETS still changes the active city and its accent. Headings group the visible rows and take no extra turns. The side rail shows the visible section. The footer stays below the list. For settings, turn ALGORITHM or press OCT- or OCT+ to change the value. PRESETS selects a city. Global groups its 18 rows under Sync, Appearance, Device, City Actions, Recording, Screen Saver, Display and Startup, and Shortcuts. MIDI Learn opens the same assignments as Advanced → MIDI. Generate, Delete and Reset Cities stay here as explicit project actions. Reset Current City restores its controls, stops Vocal and clears the shared Sample clip. Other cities retain their own phrases, steps and edits. Reset All Cities restores the factory cities and clears the shared clip. Radio is a separate global input. **Factory Reset** is separate: choose GLO → Advanced → Maintenance → Factory Reset, press OCT+ to review and SEL to stop playback and wireless, erase user data and restart. OCT− cancels. This clears city records, internal return points, saved Wi-Fi and global preferences, and session clips, voices and images. It does not erase the firmware, stock settings or radio calibration. Back up projects first and keep power connected until restart. Unowned areas are never erased. An unrecognized main save or Wi-Fi area blocks the reset; unowned optional backup slots are preserved. A reset does not delete backups exported to a computer or browser favorites. Double-tap FX for **TOOLS**, ordered Tempo, Sound, Mixer, EQ, FX, Sampler and Meters. In Tempo, KNOB1 selects BPM RELEASE: AUTO returns to the starting BPM after a sweep, MANUAL keeps the tempo reached. KNOB2 edits CITY BPM and KNOB3 sets SWING (0–40%). All three settings follow the city and are stored in its existing project record; on a queued change the selected city’s BPM and swing take effect at the downbeat without overriding an external clock. Older projects use the values already saved per city, not the last global values. There are no duplicate controls in GLO. In **TOOLS → Sound**, SELECT chooses BASS MODE or LEAD MODE; ALGORITHM switches HOLD / ALIEN for the displayed city. KNOB1 and KNOB2 also edit those two modes directly. LAYER EDIT opens the selected instrument's existing editor. The modes are saved with the city; older global overrides are not copied over existing city settings.

| Row | Setting |
| --- | --- |
| CLOCK | Select internal timing or external sync over USB or TRS. |
| SKIN | Choose Prisma, Classic or Fractal. |
| CITY COLOR | Use DEFAULT for the [city accent](skins.md) or select one of 19 global accent colors. |
| SYSTEM | Press OCT+ for firmware, flash, memory and audio timing. Press OCT− or GLO to return. |
| GENERATE CITY | Add one of 16 generated cities. The device holds up to eight cities, including the three factory cities. |
| DELETE CITY | Delete the selected generated city. The factory cities Búzios, Rio and Ibiza are protected. |
| RESET CITIES | Turn ALGORITHM to choose CURRENT CITY or ALL CITIES. CURRENT CITY resets the selected city’s settings and patterns. ALL CITIES restores the three factory cities to their defaults and removes every generated city. |
| RECORD MONITOR | ON auditions white keys during a take. OFF records silently. |
| SCREEN SAVER | Enable automatic display protection. |
| IDLE TIME | Choose 1, 3, 5, 10 or 15 minutes. The default is 5. |
| ANIMATION SPEED | Slow, Normal or Fast. |
| COLORS | Original, City or Random. |
| SAVER STYLE | Type (default), Logo or Custom from the Hub. |
| START SAVER | Press OCT+ to preview the selected Saver Style. Press a key to wake. |
| WALLPAPER | Dark (default), Light or Custom from the Hub. |
| SILENT STARTUP | Check the box to skip the spoken introduction. |
| MIDI LEARN | OCT+ opens the [controller assignments](performance.md#midi). |
| ADVANCED | OCT+ opens [Advanced](advanced.md). SELECT highlights a section, OCT+ enters, OCT- returns. Double-tap GLO from LIST or Global for a shortcut. |

BPM Release and Swing are edited in TOOLS → Tempo and apply across cities. Other shared preferences include clock, skin, color override, record monitoring, MIDI assignments and [display settings](skins.md#display). Stop playback, disable Wi-Fi and Bluetooth and stop USB playback. Leave the panel idle for at least one second and wait for the save indicator to clear. Preferences are separate from city backups. City management rows perform actions only when confirmed.

To generate, delete or reset, press OCT+ to open the confirmation. Press OCT+ again to proceed or OCT- to cancel.

## SAVE · store and recall

Press SAVE. Turn SELECT to choose a row and PRESETS to choose the city. Pause Radio and finish or cancel any Sample capture before confirming. Saving stops local playback but leaves completed recordings and Vocal phrases in RAM; they are not written to the project. Check the name on screen. Press OCT+ twice to confirm, or OCT- to cancel. Press SAVE to return to LIST.

| Row | Action |
| --- | --- |
| MAIN SAVE | Turn ALGORITHM to choose ALL CITIES or CURRENT CITY. First save the entire set if the list has changed. |
| CITY BACKUP | Turn ALGORITHM to choose SAVE, LOAD or DELETE when a copy is available. Check the city name before confirming. This is the former POINT 2 slot. |

There are eight city slots: three factory cities and up to five generated cities. Generation stops playback for a quiet city change and changes the live set; it is not an immediate flash save. Use OP11 or the individual stage controls to resume playback. After generating cities, choose MAIN SAVE → ALL CITIES and confirm with OCT+ twice.

Autosave normally waits for 33 seconds of silence. A background save writes its earlier snapshot while live city selection continues; changes made afterward still need a later save. **CURRENT CITY pauses autosave** to protect unsaved edits in other cities. Save ALL CITIES or restart to resume autosave. Restarting discards uncommitted edits. Wait for CITY SAVED (one city) or SAVED AND VERIFIED (all cities) before powering down.

Reset All Cities clears a city-only autosave pause. If you changed project format, use ALL CITIES to keep the change.

Use CITY BACKUP before experimenting. Choose LOAD to recall that city. Use MAIN SAVE to keep the result. [Project mode and compatibility](production.md#step-memory-and-migration)
