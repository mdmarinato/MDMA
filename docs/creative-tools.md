# Creative Tools · MDMA 0.9.5-rc1

[FM-1 download](../downloads/v0.9.5-rc1/README.md) · [Radio setup](advanced.md#radio) · [Stations](stations.md) · [Device checklist](hardware.md)

Double-tap **GLO**. Turn **SELECT** past Meters. Highlight **Sampler** or **Scenes** and press **OCT+**. Hold **GLO** for help. **OCT-** goes back without muting your performance. The two pages use the current skin and city color. The settings and audio clip live in RAM for this session only.

![Sampler on FM-1 Emu](../downloads/v0.9.5-rc1/10.png) ![Scenes on FM-1 Emu](../downloads/v0.9.5-rc1/11.png)

## Sampler

1. Play a local file or station through Radio, or start the UDP input. Press **OCT-** to leave the audio running.
2. Open Sampler. Use **SELECT** to highlight **CAPTURE**, then press **OCT+**. A full capture records 4096 mono samples at 11,025 Hz (about 372 ms) and starts looping. Replacing a clip or clearing it requires a second **OCT+**. Cancel the confirmation with **OCT-**.
3. Choose **GRAIN** and press **OCT+**. Start with **KNOB1** high. Sweep **KNOB2** through the sound, then turn **KNOB3** to change the grain duration. **LOOP** returns to the whole clip with a short crossfade.
4. **LIVE** stops the clip and retains it. **CLEAR** erases it. Stopping the station leaves a completed loop or grain playing. Stop both and wait for 33 seconds of silence for autosave.

| Control | Sampler | Scenes |
| --- | --- | --- |
| KNOB1 | Dry input to wet clip | 1–16 bars between decisions |
| KNOB2 | Grain position | 0–100% chance of a change |
| KNOB3 | Grain window, 128–2048 samples | 2–4 scenes, counting from the manual scene |
| KNOB4 | Tone filter, 127 bypasses it | Sequence seed, 0–127 |

## Scenes

Use **SELECT** to choose **WALK**, **RANDOM** or **OFF**. Press **OCT+** to apply. WALK moves to an adjacent scene within the range. RANDOM picks a different scene. OFF restores the manual choice on the next downbeat. Turning the knobs changes the next decision without saving a new arrangement.

Start with INTRO, 1 bar, 100% and 2 scenes. WALK alternates INTRO and GROOVE. Set 0% to hold. For a repeatable sequence keep the city, manual scene, seed and controls fixed and restart the transport. A manual scene selection starts a new phrase. The generator uses the same bar boundaries as the sequencer, including USB and TRS MIDI clock. Choose the clock in GLO.

## Hub backup over Wi-Fi

Connect on a trusted private network and [open Radio](advanced.md#radio). Enter the displayed code in the browser and stop playback. On the FM-1 Radio screen select **ALLOW BACKUP** and press **OCT+**. Within 30 seconds click **Download cities · JSON** in MDMA Hub. Each authorization works once. Open the file in City Designer and verify it before relying on it. Restore still uses USB MIDI.

The export contains live city data with a checksum. It excludes Wi-Fi credentials, the sampler clip and the temporary scene settings. Local HTTP is unencrypted. Do not forward the port. Press **ENV** on Radio to close the session.
