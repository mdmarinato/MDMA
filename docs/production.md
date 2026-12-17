# MDMA 0.9.0-rc1 · FM-1 test guide

[Published 0.8.1](../downloads/v0.8.1/README.md) · [Build and test](build.md) · [Measurements](qualification.md) · [Work log](progress.md)

This development build combines the save fixes, instrument experiments and City Designer changes for device testing. **Back up your 0.8.1 set before installing.** Keep the old JSON and firmware in a separate folder. A JSON file contains the main set. It excludes the separate POINT sectors.

## Try the editor first

Open the standalone [City Designer](backup.html) in a modern browser. Save the raw HTML locally to work offline. Start with a factory set or open a copy of a backup. The project controls appear after **Enable MGR7 for this set**. This affects only the open tab until export or device transfer.

1. Add a city. Newly created cities pick deterministic variations for each layer. Loading an existing set preserves its variation choices.
2. Choose a layer. **Next variation** cycles through its eight banks. Use **Copy pattern** and **Paste pattern** to copy drum hits or manual melodic overrides. Auto notes use the destination city's generator.
3. Choose **Instrument** to store tone, modes, mix, FX and EQ for one layer. When both sets use MGR7 the preset also recalls that layer's routes and envelope. **Full backup** saves the entire set. The library uses browser storage, which can disappear when you clear site data. Export JSON for a portable copy.
4. Choose **1, 2, 4, 8 or 16 bars**. Render the mix, one instrument or all six stems. Each link downloads a stereo 44.1 kHz, 16-bit WAV. Each render starts a fresh instance of the firmware's C engine, keeps all six generators running and isolates the chosen strip. Effects and compression run per print. Summed stems can differ from the master. The file ends at the bar boundary.
5. **Export MIDI** writes note starts for Bass, Pluck, Lead and Sparks plus drum hits on channel 10. Gates approximate articulation. Amb, auxiliary shaker, slide curves and effects are audible in WAV. MIDI is intended for editing in a DAW. Offline rendering uses full-rate drums and the normal 11.025 kHz mixer. An enabled XY path runs during export.

## Install and check the candidate

1. Use the [0.8.1 backup procedure](backup.md#transfer-over-usb). Reopen the exported file and check the active city and number of cities. Use a browser that supports Web MIDI and SysEx for USB.
2. Compare the downloaded file to the [candidate digest](../firmware/candidate.sha256). In PowerShell use `Get-FileHash .\mdma-0.9.0-rc1.fwsc -Algorithm SHA256`. The release 0.8.1 checksum applies only to 0.8.1.
3. Use the local firmware file option in the [FM-1 Firmware Hub](https://thefirmwarehub.com/firmware/mdma). Select the verified candidate for M-VAVE FM-1. Stop on any target mismatch. Keep power connected through completion. The built package identifies as `FM-1_63900001`.
4. Start with the volume low. Check the version, flash ID and save status in **GLO → SYSTEM → OCT+**. Verify your set in MGR6 before trying MGR7. If save protection is active, export the recovered set and keep the original flash intact.

## Step memory and migration

| Mode | Selection in SYSTEM | What survives a full save and restart |
| --- | --- | --- |
| MGR6 | Default | 16 shared edit records across all cities |
| MGR6 with RAM+ | Turn K1 clockwise | The first 16. The 48 extra records last until restart or replacement of the set. |
| MGR7 | Turn K2 clockwise, then SAVE ALL | Up to 64 shared records, 24 routes, six envelopes, twelve tuning offsets, four drum mute groups and 48 Studio values |

K1 changes edit capacity. A melodic record holds up to four consecutive steps. A drum shape, rule or lock uses one record. Ordinary drum hit toggles use city masks. Clear any overflow before turning off RAM+. The sequencer still has 16 steps.

K2 arms project mode and pauses autosave. Explicitly save **all cities** to persist the conversion and resume autosave. A single-city save preserves unrelated saved rows and project controls, then pauses autosave. POINT restores one city and its edits. A main-set USB restore preserves POINT. Undo history, drafts, playback phase and current meter readings are temporary.

**Capacity.** Both formats use the same 4,072-byte flash payload. MGR7 compresses a 4,556-byte image using zero runs and literals. Dense edits may exceed the sector. If SYSTEM shows PROJECT TOO LARGE, simplify patterns before saving or downloading. Keep power on until you can export a verified copy. The writer aborts before staging an oversized record.

**Rollback.** Older firmware cannot read MGR7. To keep rollback simple, first test the candidate in MGR6 and leave POINT untouched. To switch back from MGR7, export your new set, restore the original MGR6 JSON while still on the candidate, then SAVE ALL again to rotate both main sectors. Verify after reboot and re-export. An MGR7 POINT can still cause an older build to protect that slot. Avoid downgrading with MGR7 POINT data. A main backup cannot restore deleted POINT data. Physical downgrade and recovery remain unverified.

## Studio and Live

| Skin | Studio | Live |
| --- | --- | --- |
| Prisma | ![Prisma Studio](screens/rc1-prisma-studio.png) | ![Prisma Live](screens/rc1-prisma-live.png) |
| Classic | ![Classic Studio](screens/rc1-classic-studio.png) | ![Classic Live](screens/rc1-classic-live.png) |

Open **EDIT → REC**. Tap REC to cycle tools or hold it and turn SELECT. Studio and Live follow Scope. In Studio, SELECT changes bank and K1 through K4 edit the row values. Studio settings apply across the set. In MGR6 these are session controls.

| Bank | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| Duck | Depth | Attack | Release | Curve |
| Dynamics | Trigger lane | Target | MIDI response | Drum transient |
| Energy | Intro | Groove | Tension | Peak |
| Humanize | Timing | Level | Seed | Morph bars |
| MAP | Path | Speed | Size | Room send |
| Master | High pass | Mono bass | Air | Trim |
| Swing | Hat | Open | Clap | Percussion |
| Euclidean | Lane | Pulses | Length | Rotation |
| Rhythm / FX | Accent | Chance | Bass filter | Room model |
| Color | Drum body | Bass bite | Pluck edge | Lead edge |
| Space | Amb width | Sparks | Sync beats | Limit ms |
| Output | X destination | Y destination | Smoothing | Dither |

- **Ducking.** Trigger 0–5 selects Kick, Hat, Open, Clap, Perc or Noise. 6 disables triggering. Targets 0–3 select bass and synth, bass, synth or off. Zero depth, attack and release retain the original response. MIDI response acts on Bass, Lead and Amb with neutral velocity 100.
- **Motion.** Use MAP for XY motion. Paths 0–5 select the original behavior, circle, ellipse, pendulum, smooth random or Lissajous. X destinations 0–3 select pan, filter, reverb or delay. Y swaps the first two. Speed adds cycles to the two-bar period. Morph interpolates pan, filter, resonance and sends at scene or city changes. Pattern changes stay on bar boundaries.
- **Rhythm.** Energy increases filter, room and drive and can add hat and percussion hits. For a Euclidean draft try lane 4, five pulses, length 16 and rotation 2. In SEQ on Drums turn K1 to draft, K2 clockwise to preview and K3 clockwise to apply. Turn K2 left to cancel. Length zero restores the original draft. Accent and chance affect that lane during playback. Zero chance control leaves all hits eligible.
- **Editing.** In SEQ release the step, then tap REC to undo and SEL to redo while redo history is available. Six gestures are retained. Switching sets invalidates history. The editor keeps up to 32 changes per loaded set.
- **Sound.** Filter 0–2 selects classic, TPT or four-pole ladder. Room 1 selects a four-delay feedback network. HOLD uses its own deterministic sequence. Sync sets one cycle per 1–8 beats across periodic modulation routes. Zero restores per-route rates in tenths of a hertz. Lookahead adds 44 or 88 frames at 44.1 kHz.
- **Live.** Read scene, bar, six levels and step position. PEAK signals master soft limiting. LOAD GUARD indicates reduced processing. Under load the firmware may reduce drum rate, fade the room, simplify EQ and modulation updates, and bypass optional smoothing and dither. With lookahead it retains the selected delay and uses fixed attenuation. The emergency tier suspends Amb widening and master tone controls while retaining trim.

## Physical handoff

Follow the [hardware checklist](hardware.md) using the candidate version and checksum above. Compare both skins, cold start, first key, HOME safe mode, SEQ, Studio, Live, MIDI, backups and power cycles. Run six layers for 30 minutes with scene changes, rolls and Scope. Record the starting and ending LATE BLOCKS counters, peak microseconds, device revision, flash ID and any audible clicks. Compare USB and analog captures separately. Never interrupt an actual flash write to reproduce a simulated fault.
