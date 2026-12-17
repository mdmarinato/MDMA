# MDMA 0.9.0-rc4 · FM-1 test guide

[Published 0.8.1](../downloads/v0.8.1/README.md) · [Build and test](build.md) · [Measurements](qualification.md) · [Work log](progress.md)

This development build combines the save fixes, instrument experiments and City Designer changes for device testing. **Back up your 0.8.1 set before installing.** Keep the old JSON and firmware in a separate folder. A JSON file contains the main set. It excludes the separate POINT sectors.

## RC4 controls

[FM-1 firmware](../downloads/v0.9.0-rc4/mdma-0.9.0-rc4.fwsc) · [SHA-256](../downloads/v0.9.0-rc4/SHA256SUMS)

| Page | Try this | Expected result |
| --- | --- | --- |
| ARP | Use OCT− / OCT+ for layers and PRESETS for cities. Press one of the first four black keys. | Tempo stays fixed. City changes wait for the bar during playback. The keys select Intro, Groove, Tension and Peak drum scenes. |
| ARP · MIDI | Turn SELECT to a target, press SEL and move a MIDI controller. | SEL cancels learning. ENV clears the selected assignment. |
| ARP · Fill | Start drums, turn ALGO for fill length and press REC. | The fill waits for the next bar. Press REC again before the bar to cancel. |
| SEQ · Drums | Press ALL with no lanes muted, then press it again. | All lanes mute together. If any are muted, ALL clears the mutes. |
| MAP | Toggle SEL and use REC for Scope. | The static view stops animation while audio continues. |
| SAVE | Use SELECT for MAIN SAVE or CITY BACKUP. Turn ALGO to change scope or action. | OCT+ opens the review. Check the city and action, then confirm with OCT+ or cancel with OCT−. |

**MAIN SAVE** defaults to all cities. Saving only the current city pauses autosave. Save all cities to resume. **CITY BACKUP** uses the former POINT 2 slot. Check the displayed name before replacing, loading or deleting the copy. A USB backup of the main set excludes that copy.

## Try the editor first

Open the standalone [City Designer](backup.html) in a modern browser. Save the raw HTML locally to work offline. Start with a factory set or open a copy of a backup. The project controls appear after **Enable MGR7 for this set**. This affects only the open tab until export or device transfer.

1. Add a city. Newly created cities pick deterministic variations for each layer. Loading an existing set preserves its variation choices.
2. Choose a layer. **Next variation** cycles through its eight banks. Use **Copy pattern** and **Paste pattern** to copy drum hits or manual melodic overrides. Auto notes use the destination city's generator.
3. Choose **Instrument** to store tone, modes, mix, FX and EQ for one layer. When both sets use MGR7 the preset also recalls that layer's routes and envelope. **Full backup** saves the entire set. The library uses browser storage, which can disappear when you clear site data. Export JSON for a portable copy.
4. Choose **1, 2, 4, 8 or 16 bars**. Render the mix, one instrument or all six stems. Each link downloads a stereo 44.1 kHz, 16-bit WAV. Each render starts a fresh instance of the firmware's C engine, keeps all six generators running and isolates the chosen strip. Effects and compression run per print. Summed stems can differ from the master. The file ends at the bar boundary.
5. **Export MIDI** writes note starts for Bass, Pluck, Lead and Sparks plus drum hits on channel 10. Lead and sequenced Bass gates follow ties, rests and retriggers. Other gates approximate articulation. Every bar lasts exactly 1,920 MIDI ticks at 480 PPQN. Amb, auxiliary shaker, slide curves and effects are audible in WAV. MIDI is intended for editing in a DAW. Offline rendering uses full-rate drums and the normal 11.025 kHz mixer. An enabled XY path runs during export.

## Try the Phrase bank

| Prisma · 13 | Classic · 13 |
| --- | --- |
| ![Prisma Phrase](screens/rc3-prisma-phrase.png) | ![Classic Phrase](screens/rc3-classic-phrase.png) |

**On the FM-1** open **EDIT → REC**, cycle REC to **Studio**, then turn SELECT to **13 · PHRASE**. Try it in default MGR6 first. Enable the Lead and Pluck layers and select Groove. Start with K1 on **4 BAR**, K2 on **AUTO**, K3 at **86** and K4 at **85**. The settings are temporary in MGR6.

**In City Designer** enable MGR7 in a local copy. Select **Try Lead**, then **Compare off / on**. This renders two mixes without touching the device. Play either loop. Starting the other player moves its playhead to the current position. The score follows the active loop, with Bass in blue, Lead in mint and Pluck in amber. Bass and Lead bars show gate duration and Pluck marks show attacks. New edits take effect on the next render. **Reset phrasing** clears all four settings. Undo restores them.

| Control | What to listen for |
| --- | --- |
| K1 · Lead cycle | Off keeps the existing generator. Choose 4, 2 or 1 bar. The full cycle plays a motif, answers it, varies it and resolves to the root. |
| K2 · Density | Auto or 100 plays the scored pattern. At 1–99%, repeatable thinning leaves more space and keeps downbeats and the final resolution. |
| K3 · Accent | Turn up to soften weaker subdivisions relative to the downbeat. |
| K4 · Pluck reply | Turn up to answer Lead gaps on steps 7 and 15. The reply can replace an automatic Pluck hit. Zero preserves the original Pluck pattern. |

The Lead sound origin selects the motif. Intro thins it, Tension adds an anticipation and Peak adds pickup notes. A manual note, rest or tie overrides Auto on its lane. Alien Lead retains its own generator. These controls apply across the set. No extra step records are allocated.

## Try Bass and Synth

| Prisma · 14 | Classic · 14 |
| --- | --- |
| ![Prisma Bass and Synth](screens/rc3-prisma-synth.png) | ![Classic Bass and Synth](screens/rc3-classic-synth.png) |

**On the FM-1** start on Búzios with Bass and Lead enabled. Open EDIT, press REC, then hold REC and turn SELECT to Studio. Release REC. Turn SELECT to bank 14. Set the controls below, play Groove and switch scenes. Try four bars before shortening the cycle. Use HOLD mode for Bass. ALIEN keeps its own note generator.

| Control | Starting value | Listen for |
| --- | ---: | --- |
| K1 · Bass cycle | 4 BAR | The sound origin selects one of 19 motifs. A cycle of four, two or one bar follows the scene. OFF restores the previous generator. |
| K2 · Glide | 72 | Connected attacks glide. A rest breaks the slide. |
| K3 · Bass body | 82 | Blend in the fundamental. Compare with zero on the same pattern. |
| K4 · Lead triangle | 88 | Soften the Lead waveform without changing its note sequence. |

**In City Designer** choose **Try Lead**, **Try Bass / Synth**, then **Compare both banks**. The first four-bar take bypasses banks 13 and 14. The second uses the current settings. Each bank also has its own comparison button that leaves the other bank unchanged. Both takes share the city, scene, swing, tempo and step edits. Start the other player to follow the same position in the loop. The score and caption follow playback.

**Compare scenes** works on both MGR6 and MGR7. In Offline export, choose different scenes for A and B, then render. Both use the full mix for four bars. Changing the comparison leaves the selected scene, saved patterns and project format untouched. Start with Groove and Tension in Babilônia or São Paulo. Listen for differences in drums and accents when the Bass attacks line up.

**Match loop levels** attenuates the louder player to the lower RMS at render time. Uncheck and render again to compare original levels. WAV downloads always contain the original levels. All comparisons run locally and leave the open set unchanged. The project controls show the bank and K1–K4 numbers used by the FM-1.

## Install and check the candidate

1. Use the [0.8.1 backup procedure](backup.md#transfer-over-usb). Reopen the exported file and check the active city and number of cities. Use a browser that supports Web MIDI and SysEx for USB.
2. Compare the downloaded file to the [candidate digest](../firmware/candidate.sha256). In PowerShell use `Get-FileHash .\mdma-0.9.0-rc4.fwsc -Algorithm SHA256`. The release 0.8.1 checksum applies only to 0.8.1.
3. Use the local firmware file option in the [FM-1 Firmware Hub](https://thefirmwarehub.com/firmware/mdma). Select the verified candidate for M-VAVE FM-1. Stop on any target mismatch. Keep power connected through completion. The built package identifies as `FM-1_63900001`.
4. Start with the volume low. Check the version, flash ID and save status in **GLO → SYSTEM → OCT+**. Verify your set in MGR6 before trying MGR7. If save protection is active, export the recovered set and keep the original flash intact.

## Step memory and migration

| Mode | Selection in SYSTEM | What survives a full save and restart |
| --- | --- | --- |
| MGR6 | Default | 16 shared edit records across all cities |
| MGR6 with RAM+ | Turn K1 clockwise | The first 16. The 48 extra records last until restart or replacement of the set. |
| MGR7 | Turn K2 clockwise, then SAVE ALL | Up to 64 shared records, 24 routes, six envelopes, twelve tuning offsets, four drum mute groups and 56 Studio values |

K1 changes edit capacity. A melodic record holds up to four consecutive steps. A drum shape, rule or lock uses one record. Ordinary drum hit toggles use city masks. Clear any overflow before turning off RAM+. The sequencer still has 16 steps.

K2 arms project mode and pauses autosave. Explicitly save **all cities** to persist the conversion and resume autosave. A single-city save preserves unrelated saved rows and project controls, then pauses autosave. CITY BACKUP restores one city and its edits. A main-set USB restore preserves the backup. Undo history, drafts, playback phase and current meter readings are temporary.

**Capacity.** Each flash payload holds 4,072 bytes. The editor shows how many bytes the compressed MGR7 data needs, including headers and extensions. The same encoder counts and writes the bytes. If the size exceeds the limit, undo or simplify edits before export or transfer. An oversized project cannot be staged. Keep power on until you can export a verified copy.

| Controls in the project | Extension after the compressed base | Earliest candidate |
| --- | --- | --- |
| Banks 13 and 14 all zero | None | RC1 |
| Only bank 13 has nonzero settings | PHR1 · 8 bytes | RC2 |
| Any bank 14 setting is nonzero | PHR2 · 12 bytes including bank 13 | RC3 |

**Rollback.** Firmware 0.8.1 cannot read MGR7. A cycle set to OFF can leave other values nonzero. Reset all four controls in a bank to remove that bank's extension on the next full save. Earlier candidates cannot read newer extensions in either a main sector or a POINT. To keep rollback simple, first test the candidate in MGR6 and leave POINT untouched. To switch back from MGR7, export your new set, restore the original MGR6 JSON while still on the candidate, then SAVE ALL again to rotate both main sectors. Verify after reboot and re-export. An MGR7 POINT can still cause an older build to protect that slot. Avoid downgrading with MGR7 POINT data. A main backup cannot restore deleted POINT data. Physical downgrade and recovery remain unverified.

## Studio and Live

| Skin | Studio | Live |
| --- | --- | --- |
| Prisma | ![Prisma Studio](screens/rc3-prisma-studio.png) | ![Prisma Live](screens/rc3-prisma-live.png) |
| Classic | ![Classic Studio](screens/rc3-classic-studio.png) | ![Classic Live](screens/rc3-classic-live.png) |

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
| [Phrase](#try-the-phrase-bank) | Lead cycle | Density | Accent | Pluck reply |
| [Bass / Synth](#try-bass-and-synth) | Bass cycle | Glide | Bass body | Lead triangle |

- **Ducking.** Trigger 0–5 selects Kick, Hat, Open, Clap, Perc or Noise. 6 disables triggering. Targets 0–3 select bass and synth, bass, synth or off. Zero depth, attack and release retain the original response. MIDI response acts on Bass, Lead and Amb with neutral velocity 100.
- **Motion.** Use MAP for XY motion. Paths 0–5 select the original behavior, circle, ellipse, pendulum, smooth random or Lissajous. X destinations 0–3 select pan, filter, reverb or delay. Y swaps the first two. Speed adds cycles to the two-bar period. Morph interpolates pan, filter, resonance and sends at scene or city changes. Pattern changes stay on bar boundaries.
- **Rhythm.** Energy increases filter, room and drive and can add hat and percussion hits. For a Euclidean draft try lane 4, five pulses, length 16 and rotation 2. In SEQ on Drums turn K1 to draft, K2 clockwise to preview and K3 clockwise to apply. Turn K2 left to cancel. Length zero restores the original draft. Accent and chance affect that lane during playback. Zero chance control leaves all hits eligible.
- **Editing.** In SEQ release the step, then tap REC to undo and SEL to redo while redo history is available. Six gestures are retained. Switching sets invalidates history. The editor keeps up to 32 changes per loaded set.
- **Sound.** Filter 0–2 selects classic, TPT or four-pole ladder. Room 1 selects a four-delay feedback network. HOLD uses its own deterministic sequence. Sync sets one cycle per 1–8 beats across periodic modulation routes. Zero restores per-route rates in tenths of a hertz. Lookahead adds 44 or 88 frames at 44.1 kHz.
- **Live.** Read scene, bar, six levels and step position. PEAK signals master soft limiting. Check CPU GUARD in the mixer for reduced processing. Under load the firmware may reduce drum rate, fade the room, simplify EQ and modulation updates, and bypass optional smoothing and dither. With lookahead it retains the selected delay and uses fixed attenuation. The emergency tier suspends Amb widening and master tone controls while retaining trim.

## Physical handoff

Follow the [hardware checklist](hardware.md) using the candidate version and checksum above. Compare both skins, cold start, first key, HOME safe mode, SEQ, Studio, Live, MIDI, backups and power cycles. Run six layers for 30 minutes with scene changes, rolls and Scope. Record the starting and ending LATE BLOCKS counters, peak microseconds, device revision, flash ID and any audible clicks. Compare USB and analog captures separately. Never interrupt an actual flash write to reproduce a simulated fault.
