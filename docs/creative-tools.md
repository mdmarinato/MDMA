# Creative Tools · MDMA 0.9.6

[FM-1 download](../downloads/v0.9.6/README.md) · [Radio setup](advanced.md#radio) · [Stations](stations.md) · [Device checklist](hardware.md)

Double-tap **FX** to open **TOOLS**, turn **SELECT** to **Sampler**, then press **OCT+**. For **Scenes**, use **GLO → Advanced**. Hold **GLO** for help. **OCT-** goes back without muting your performance. The two pages use the current skin and city color. The settings and audio clip live in RAM for this session only.

![Sampler on FM-1 Emu](screens/v0.9.5/mode-10.png) ![Scenes on FM-1 Emu](screens/v0.9.5/mode-11.png)

## Vocal

On LIST turn SELECT to **VOCAL**, directly below SAMPLE. EDIT opens a 40-character keyboard. REC opens it too. While editing, REC clears the draft. Turn SELECT to a letter, space, hyphen or period, then tap OCT+ to add it. ENV removes one character. **SEL** applies the phrase and plays it. OCT- cancels. Try `HELLO WORLD` or `MAKE MUSIC`.

**One voice per city.** Turn PRESETS to change city on LIST or in the text editor. On the Vocal row, ALGORITHM cycles ONCE, LOOP and BEAT. Each city retains its applied phrase, unfinished draft, pitch, speed, clarity, level and mode until power off. During playback the change waits for the bar. In the editor press **FX** to copy the draft, change city and press **SEQ** to paste. Check the text and press **SEL** to apply or **OCT-** to cancel.

![Vocal controls](screens/v0.9.6/vocal.png) ![Vocal keyboard](screens/v0.9.6/vocal-editor.png)

- **KNOB1–4** control pitch, speed, clarity and level. Play a keyboard note to retrigger the phrase at a different pitch.
- **SEQ** cycles ONCE, LOOP and BEAT. ONCE plays through. LOOP repeats until stopped. BEAT starts one word per quarter note and can cut a long word short. With BEAT selected, PLAY/STOP toggles the drum and bass backing. Select ONCE to leave beat triggering.
- **SEL** plays the full phrase or stops a manual audition. Applying text and playing a keyboard note also play the whole phrase, even in BEAT. Automatic word triggers resume afterwards. While typing it applies text instead. The phone and computer can stay disconnected.
- The local three-formant voice uses a short English pronunciation table and letter rules. Unfamiliar words may need phonetic spelling. Text, controls and mode last for this session. Editing the phrase leaves the spoken [startup message](skins.md#display) intact.

## Sampler

**First loop.** Play a station or local WAV in the Hub. From LIST, turn SELECT to SAMPLE and tap REC. CHOP records about 0.37 seconds and previews the clip. Back on the SAMPLE row, use KNOB1 to blend the live source with the loop and SEL to toggle playback. Open **TOOLS → Sampler**, press EDIT until **CHOP**, then adjust Start, Length, Reverse or Pitch. The waveform highlights the selected region; the adjacent curve displays the TONE filter response. Start in FREE before using DERIVE (drum-derived timing) or USER (manual steps). There is one shared recording in RAM; it clears at power-off.

Each city has its own edit controls, step pattern and FX. All cities use one shared RAM recording. Capturing again replaces that recording everywhere. Session edits and clips disappear at power off. Use PRESETS to switch cities in LIST and in the editor. ALGORITHM cycles the Sample pattern mode (FREE, DERIVE, USER) on the Sample row and in its editor.

On LIST choose **SAMPLE**. REC requests a capture. EDIT opens the sound editor. FX opens Lorenz and applies it to an existing clip. SEL toggles the clip and live input. SEQ opens the pattern. Press EDIT inside the editor to move between SOUND, CHOP and LORENZ.

| Bank | KNOB1 | KNOB2 | KNOB3 | KNOB4 |
| --- | --- | --- | --- | --- |
| SOUND | Mix | Position | Grain length | Tone |
| CHOP | Start | Length | Reverse | Pitch ±12 semitones |
| LORENZ | Rate | Position depth | Pitch depth | Stereo movement |
| STEPS | Mode | Slice | Step pitch | Level or variation |

LORENZ moves grain position, pitch and pan along a bounded chaotic trajectory. In STEPS, FREE leaves the loop running, DERIVE follows the city drum pattern with variations and USER accepts your own hits. The grid is read-only in FREE and DERIVE; DERIVE still shows its pattern and playhead. Choose USER explicitly with ALGORITHM or KNOB1, then use SELECT and OCT+ or the white keys to toggle a hit. This edits only the manual pattern. The 16 steps and captured sound stay in RAM.

![Lorenz controls](screens/v0.9.5/lorenz-10.png) ![Step editor](screens/v0.9.5/user-10.png)

### CHOP and LOOP capture

In the Sampler editor press **ENV** to pick CHOP or LOOP for the next recording, then **REC**. When replacing an existing clip, press REC again to confirm or OCT- to cancel.

- **CHOP** preserves the 4,096-sample, 11,025 Hz capture. Use the 16-step pattern or trigger the trimmed recording as a one-shot with MIDI channel 7 at C4 (note 60) for original pitch. Velocity controls the contribution. Note-off does not cut the hit. Channel 7 retains its normal behavior when no CHOP is loaded; a matching global MIDI channel filter still applies.
- **LOOP** records exactly one 4/4 bar at the tempo selected at capture (1–4 seconds). With the transport running, it waits for the next downbeat. When stopped, it starts immediately. The longer, companded mono clip uses the same sample memory with a more compact encoding and a lower sample rate than CHOP. LOOP plays continuously and does not use CHOP trim, grains or the step gate. Recapture after a significant tempo change. Press OCT- to cancel an armed or active LOOP, or choose LIVE to retain a finished clip without playing it.

### First CHOP walkthrough

1. Play a local file or station through Radio, or start the UDP input. Press **OCT-** to leave the audio running.
2. Open Sampler. Use **SELECT** to highlight **CAPTURE**, then press **OCT+**. A default CHOP records 4,096 mono samples at 11,025 Hz (about 372 ms) and previews the recording. Replacing a clip or clearing it requires a second **OCT+**. Cancel the confirmation with **OCT-**.
3. Choose **GRAIN** and press **OCT+**. Start with **KNOB1** high. Sweep **KNOB2** through the sound, then turn **KNOB3** to change the grain duration. **LOOP** returns to the whole clip with a short crossfade.
4. **LIVE** stops the clip and retains it. **CLEAR** erases it. Stopping the station leaves a completed loop or grain playing. Stop both and wait for 33 seconds of silence for autosave.

| Control | Sampler | Scenes |
| --- | --- | --- |
| KNOB1 | Dry input to wet clip | 1–16 bars between decisions |
| KNOB2 | Grain position | 0–100% chance of a change |
| KNOB3 | Grain window, 128–2048 samples | 2–4 scenes, counting from the manual scene |
| KNOB4 | Tone filter, 127 bypasses it | Sequence seed, 0–127 |

## Mixing all eight layers

Open **TOOLS → Mixer, FX, EQ or Meters** and turn SELECT through the six instruments, Sample and Vocal. On Vocal press FX directly. In the Sample editor press FX for effects. On the Sample row FX still opens Lorenz. The session strips have volume, pan, filter, resonance, four EQ bands, reverb, delay, phaser and drive. Their short spatial effects are independent so USB recording can separate synth and network audio. The meters show each layer plus the synth bus. In Mixer, FX and EQ, ALGORITHM changes the mode of a focused Sample or Vocal strip. In Meters it does not change anything. PRESETS changes city in all four views.

In **TOOLS → FX**, choose a layer and press **REC** to store its four FX values for this city and scene. When AUTO is visible, turns update that scene. **ENV** clears the override and returns to the layer settings. Store contrasting values in INTRO and GROOVE, then try WALK with two scenes at 100% and one bar. Changes follow scene transitions. This automation lasts for the session and is separate from the project save.

## Scenes

Use **SELECT** to choose **WALK**, **RANDOM** or **OFF**. Press **OCT+** to apply. WALK moves to an adjacent scene within the range. RANDOM picks a different scene. OFF restores the manual choice on the next downbeat. Turning the knobs changes the next decision without saving a new arrangement.

Start with INTRO, 1 bar, 100% and 2 scenes. WALK alternates INTRO and GROOVE. Set 0% to hold. For a repeatable sequence keep the city, manual scene, seed and controls fixed and restart the transport. A manual scene selection starts a new phrase. The generator uses the same bar boundaries as the sequencer, including USB and TRS MIDI clock. Choose the clock in GLO.

## Hub backup over Wi-Fi

Connect on a trusted private network and [open Radio](advanced.md#radio). Enter the displayed code in the browser and stop playback. On the FM-1 Radio screen select **ALLOW BACKUP** and press **OCT+**. Within 30 seconds click **Download cities · JSON** in MDMA Hub. Each authorization works once. Open the file in City Designer and verify it before relying on it. Restore still uses USB MIDI.

The export contains live city data with a checksum. It excludes Wi-Fi credentials, the sampler clip, vocal text, session effects, device preferences and temporary scene settings. Local HTTP is unencrypted. Do not forward the port. Press **ENV** on Radio to close the session.
