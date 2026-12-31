# Creative Tools · MDMA 0.9.9

Original 0.9.9 guide with later creative-tool notes; use the current release notes for version-specific changes.

[Current release · MDMA 1.3.0](https://github.com/mdmarinato/MDMA/releases/tag/v1.3.0) · [Changes](../CHANGELOG.md) · [City Designer in the cockpit ZIP](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/MDMA-Performance-1.3.0.zip) · [Verification](qualification.md)

[Earlier 0.9.6 download](../downloads/v0.9.6/README.md) · [Radio setup](advanced.md#radio) · [Stations](stations.md) · [Device checklist](hardware.md)

Double-tap **FX** to open **TOOLS**, turn **SELECT** to **Sampler**, then press **OCT+**. For **Scenes**, use **GLO → Advanced**. Hold **GLO** for help. **OCT-** goes back without muting your performance. The two pages use the current skin and city color. The settings and audio clip live in RAM for this session only.

![Sampler on FM-1 Emu](screens/v0.9.9/mode-14.png) ![Scenes on FM-1 Emu](screens/v0.9.9/mode-6.png)

## Vocal

LIST shows all eight layers together. Turn SELECT past **SPARKS** to focus **VOCAL** and **SAMPLE** without scrolling. SAMPLE remains OFF before capture. Select SAMPLE without a take and press SEL to open Radio or EDIT / REC to open Capture directly. On **VOCAL**, EDIT opens a 40-character keyboard. REC opens it too. While editing, REC clears the draft. Turn SELECT to a letter, space, hyphen or period, then tap OCT+ to add it. ENV removes one character. **SEL** applies the phrase and plays it. OCT- cancels. Try `HELLO WORLD` or `MAKE MUSIC`.

**One voice per city.** Turn PRESETS to change city on LIST or in the text editor. On the Vocal or Sample row, ALGORITHM cycles PUNCH, LOOP and BEAT, except while LFO is active, when it selects A–D. The LIST row shows the playback mode and playback status separately. Each city retains its applied phrase, unfinished draft, pitch, speed, clarity, level and mode until power off. During playback the change waits for the bar. In the editor press **FX** to copy the draft, change city and press **SEQ** to paste. Check the text and press **SEL** to apply or **OCT-** to cancel.

![Vocal controls](screens/v0.9.9/vocal.png) ![Vocal keyboard](screens/v0.9.9/vocal-editor.png)

- In MIX, **KNOB1–4** control volume, pan, filter and resonance. Hold FX and turn SELECT to choose SOUND for pitch, speed, clarity and level. Tap ENV for attack, decay, sustain and release. LFO offers four independent amplitude-modulation slots A–D: K1 shape, K2 phase, K3 depth and K4 rate. ALGORITHM selects the slot. Tap the active button again to return to the previous bank. Play a keyboard note to retrigger the phrase at a different pitch.
- **SEQ** opens the Vocal pattern from LIST. ALGORITHM selects PUNCH, LOOP or BEAT. PUNCH plays the phrase once, and LOOP repeats. In BEAT, SELECT chooses a step; OCT+ or a white key toggles it. Each lit step starts the next word. The default pattern starts one word per quarter note. SEL enables or disables Vocal; SEQ returns to LIST.
- **SEL** starts or stops PUNCH and LOOP; in BEAT it arms or disarms the word pattern. PLAY toggles drums and bass in every mode. With BEAT armed, the groove clock advances the pattern. Applying text or playing a keyboard note auditions the whole phrase, even in BEAT. While typing it applies text instead. The phone and computer can stay disconnected.
- The local three-formant voice uses a short English pronunciation table and letter rules. Unfamiliar words may need phonetic spelling. Text, controls and mode last for this session. Editing the phrase leaves the spoken [startup message](skins.md#display) intact.

## Sampler

1. Play a station or WAV in Radio (direct UDP audio also works). Press **REC** on the Radio screen or double-tap **FX** and choose **TOOLS → Sampler**. If the editor shows an existing clip, press REC to open CAPTURE.
2. In **CAPTURE**, turn **SELECT** to choose **CHOP** (0.37 seconds) or **LOOP** (one 4/4 bar). **ALGORITHM** changes the selected style (CHOP uses Normal, Grain or Lorenz and LOOP uses As Is, Warm or Dark). Press **REC** to record. While waiting for the downbeat, OCT− cancels and keeps the previous take. Once new audio begins, recording replaces the shared clip across all cities. OCT− then discards the incomplete take.
3. From a recorded Sample editor, tap **FX** to adjust effects. **OCT−** or **FX** returns to the same editor. Entering FX via Tools still returns to Tools. Press **HOME** for LIST. **VOCAL** and **SAMPLE** occupy the last two rows. The completed clip plays as its own layer. Select SAMPLE, then use **SEL** to play or stop it; PLAY remains the drum/bass transport. ALGORITHM cycles **PUNCH** (one complete short clip or bar), **LOOP** (repeat), or **BEAT** (drum-derived or user pattern gate). The recorded length and playback mode are independent; change the next recording length in Capture. Both short and bar takes can be gated; short takes also support pitched slices. Mode changes stop the strip without discarding its take or pattern. MIX controls volume, pan, filter and resonance, including before capture. Hold FX and turn SELECT to choose SOUND to adjust level, tone, low EQ and high EQ. Radio volume, Stop and Wi-Fi shutdown do not affect the stored audio. MASTER controls the combined output.
4. Press **EDIT** on SAMPLE for the waveform. CHOP shows the trim selection; LOOP shows the full bar, level, tone and low/high EQ. Clear the clip with **ENV**, then **OCT+** in the clip editor.

**CHOP.** KNOB1–4 set start, length, reverse and pitch. Hold FX and turn SELECT to choose SOUND for level and tone; SELECT chooses NORMAL, GRAIN or LORENZ playback there. While the clip plays, SOUND shows the active algorithm and its controls. When playback stops, SOUND shows the mode recalled for this city. Tap FX from the SAMPLE row to cycle MIX, FX and EQ without changing playback. Trigger a pitched one-shot on MIDI channel 7 with C4 (note 60) for original pitch. Velocity controls the one-shot level.

**Pattern.** Press SEQ from a recorded CHOP or bar. FREE has no step gate. DERIVE gates from the drum pattern; KNOB4 changes its variation. Neither shows the grid or edits the manual pattern. Switch to USER with ALGORITHM to show the grid, then use SELECT to choose a step. KNOB1 turns the hit off to the left or on to the right. OCT+ and the white keys also toggle hits. KNOB2–4 edit slice, pitch and level on CHOP. On a bar take, only gate and level are edited; the loop retains its phase.

**LOOP.** When the groove is running, capture waits for the next downbeat. When stopped, capture starts immediately. In the LOOP editor, KNOB1 changes level and KNOB2 changes tone. KNOB3 and KNOB4 cut or boost the Sample strip’s low and high EQ; zero preserves the current sound. The same controls appear in TOOLS → EQ. A bar take bypasses the CHOP trim and grains. In BEAT mode it can be gated without resetting its phase. Recapture after a significant change in tempo.

One recording is shared across cities and clears at power-off. Per-city controls and step patterns are separate. TOOLS → Mixer, FX, EQ and Meters retain the Sample and Vocal strips; PRESETS changes city. A clip is mixed separately from Radio and has its own filter, EQ and effects.

## Mixing all eight layers

Open **TOOLS → Mixer, FX, EQ or Meters** and turn SELECT through the six instruments, Sample and Vocal. On the Vocal or Sample row, a short FX tap cycles the footer banks without leaving LIST. Hold FX and turn knobs 1–4 on stage to apply Tone, Echo, Space and Drive across all eight layers. Release FX to restore the saved controls. In the Sample editor with a clip loaded, FX opens the full effect strip. The session strips have volume, pan, filter, resonance, four EQ bands, reverb, delay, phaser and drive. Their short spatial effects are independent so USB recording can separate synth and network audio. The meters show each layer plus the synth bus. In Mixer, FX and EQ, ALGORITHM changes the mode of a focused Sample or Vocal strip. In Meters it does not change anything. PRESETS changes city in all four views.

In **TOOLS → FX**, choose a layer and press **REC** to store its four FX values for this city and scene. When AUTO is visible, turns update that scene. **ENV** clears the override and returns to the layer settings. Store contrasting values in INTRO and GROOVE, then try WALK with two scenes at 100% and one bar. Changes follow scene transitions. This automation lasts for the session and is separate from the project save.

## Scenes

Use **SELECT** to choose **WALK**, **RANDOM** or **OFF**. Press **OCT+** to apply. WALK moves to an adjacent scene within the range. RANDOM picks a different scene. OFF restores the manual choice on the next downbeat. Turning the knobs changes the next decision without saving a new arrangement.

Start with INTRO, 1 bar, 100% and 2 scenes. WALK alternates INTRO and GROOVE. Set 0% to hold. For a repeatable sequence keep the city, manual scene, seed and controls fixed and restart the transport. A manual scene selection starts a new phrase. The generator uses the same bar boundaries as the sequencer, including USB and TRS MIDI clock. Choose the clock in GLO.

## Hub backup over Wi-Fi

Connect on a trusted private network and [open Radio](advanced.md#radio). Enter the displayed code in the browser and stop playback. On the FM-1 Radio screen select **ALLOW BACKUP** and press **OCT+**. Within 30 seconds click **Download cities · JSON** in MDMA Hub. Each authorization works once. Open the file in City Designer and verify it before relying on it. Restore still uses USB MIDI.

The export contains live city data with a checksum. It excludes Wi-Fi credentials, the sampler clip, vocal text, session effects, device preferences and temporary scene settings. Local HTTP is unencrypted. Do not forward the port. Press **ENV** on Radio to close the session.
