# MDMA Studio and project guide

[MDMA 1.3.0](https://github.com/mdmarinato/MDMA/releases/tag/v1.3.0) · [Changes](../CHANGELOG.md) · [City Designer in the cockpit ZIP](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/MDMA-Performance-1.3.0.zip) · [Verification](qualification.md)

**Public archive 0.9.6** · [Matching City Designer](https://raw.githubusercontent.com/mdmarinato/MDMA/62b3aec1608df891f9dd2e9c142e5fec4f1f2284/docs/backup.html). Project formats remain compatible with 0.8.5. Wi-Fi credentials stay outside project exports.

[Download the 0.9.6 archive](../downloads/v0.9.6/README.md) · [Build and test](build.md) · [Measurements](qualification.md) · [Work log](progress.md)

**Back up your cities before installing.** Keep the original JSON and previous firmware. The main set and the separate CITY BACKUP use different flash slots. A JSON export covers the main set.

## Playing 1.0.0

**Start with MASTER low.** PLAY can start the drums when SAMPLE is empty. Press REC to open Capture. Select the source with K3. Use ALGORITHM to choose CHOP or LOOP for the next take. Changing the format leaves the playing take intact. In Sample SEQ, ALGORITHM selects FREE, DERIVE or USER. In LIST it selects PUNCH, LOOP or BEAT for either session strip, and does not change the capture length.

On VOCAL or SAMPLE in LIST, tap EDIT to open its editor. EDIT + FX is an alternative. Hold FX and turn SELECT to SOUND for the compact controls. ENV gives K1–K4 attack, decay, sustain and release. LFO gives four amplitude-modulation slots A–D, selected by ALGORITHM; K1/K2 adjust shape and phase, K3/K4 depth and rate, matching the main layers’ depth/rate positions. Start at zero depth, raise it slowly, then return it to zero. The neutral ENV setting is 0 / 0 / 127 / 0. These settings stay separate for each strip and city until power-off. Capture the audio separately before changing firmware.

Use the [device checklist](hardware.md) for physical validation. The optional [LINK translator](rc/deck-link.md) runs on a computer and still needs testing with external equipment.

Use the [control guide](controls.md) to play, shape the selected instrument, switch mix banks and record into a pattern. New sets use MGR7. Read the [migration steps](#step-memory-and-migration) before saving.

### Shape a phrase while it plays

Start playback in LIST. Hold FX and turn knob 1 for Tone, 2 for Echo, 3 for Space or 4 for Drive. Try adding echo on the last two beats, then release FX on the downbeat. LIVE MASTER FX acts on all eight layers, including Sample and Vocal. Release FX or stop to return smoothly to your current settings. The gesture is temporary and leaves saved controls alone. The same gesture works on MAP and MIX.

### Move a pattern

1. Enter SEQ. Hold SEQ and press OCT- to copy. Release SEQ to stay on the page. A short press of SEQ alone still exits.
2. Choose the destination. Drums copy all six visible rows for the current scene and variation, including a visible draft. The destination keeps its timing, dynamics, probability rules and effect locks. Apply or cancel any pending draft before pasting.
3. Bass, Pluck, Lead and Sparks exchange manual notes, rests, ties and Auto across layers and variations. Auto follows the destination generator. Melodic overrides apply across scenes. Amb has no step pattern.
4. Hold SEQ and press OCT+ to paste. REC undoes the change and SEL redoes it. If the shared records or compressed bytes run out, the original pattern stays intact. Clear unused overrides or simplify the set before retrying.

## City cycles

[Archived 0.9.6 firmware](../downloads/v0.9.6/README.md) · [Checksum](../downloads/v0.9.6/SHA256SUMS)

| Skin | Lead · City 8 | Bass · City 16 |
| --- | --- | --- |
| Prisma | ![Prisma Lead](screens/prisma-city-lead.png) | ![Prisma Bass](screens/prisma-city-bass.png) |
| Classic | ![Classic Lead](screens/classic-city-lead.png) | ![Classic Bass](screens/classic-city-bass.png) |

1. Start with a disposable copy of your project. Hold FX, turn SELECT to STUDIO and release FX. Select bank 13 for Lead or 14 for Bass. Turn knob 1 past the original cycles to **CITY 4**, **CITY 8** or **CITY 16**. The number counts bars. Each layer can use its own length.
2. Try Lead with density 0, accent 86 and Pluck reply 85. Add Bass with glide 72, body 82 and Lead triangle 88. Manual steps and Alien voices retain priority. The Bass cycle accents existing percussion. The Lead cycle adjusts the generated ambience and Sparks.
3. In Babilônia and São Paulo compare Groove with Tension. Listen for the second-bar answer and the final pickup. Intro leaves space, Groove settles, Tension anticipates the beat and Peak doubles the pickup. Chains keep moving through the phrase. A queued city starts its own call at the bar line.
4. In the offline editor, enable MGR7 on a copy and click **Try City 8 bars**. Compare scenes over four bars or export the full eight bars. Try the colour controls one at a time. Compare the two Bass filters with the same notes. Listen for changes in the attack of Pluck and Sparks. The Smooth setting adds one output frame.
5. In MGR7, entering a City cycle pauses autosave. **Save All** persists the project using PHR3. The 0.8.2 firmware and editor cannot open PHR3. Avoid writing CITY BACKUP in this format if you plan to downgrade.

**Returning to 0.8.2.** Export your new project separately. To roll back a conversion or a PHR3 save, keep the original 0.8.2-compatible JSON ready. While running 1.0.0, 0.9.6 or 0.8.5, restore the original compatible JSON twice over USB, waiting for successful verification each time. This rotates both main sectors. With MGR6, do not press Save All during this procedure, as that would convert the set again. Reboot and verify the recovered set before installing 0.8.2. A main restore does not replace a separate CITY BACKUP. The physical downgrade remains unverified.

## Performance controls

In the [Advanced menu](advanced.md), use OCT+ to open and arm MIDI LEARN, choose a MIXER menu item or keep a take in LIST. OCT- cancels or goes back. REC also cancels a take.

The table follows 1.0.0. For an older installation, use its [matching guide](../downloads/README.md).

| Page | Try this | Expected result |
| --- | --- | --- |
| LIST, MAP or MIXER | Press black keys 1–4. | Choose the Intro, Groove, Tension or Peak drum scene directly. |
| ARP | Hold white keys. Use OCT- / OCT+ for layers and PRESETS for cities. | Play even if every layer was off. A city change during playback waits for the bar. |
| ARP · Scenes | Select Peak on the fourth black key and hold a chord for several bars. | Peak stays selected. Keys 5–10 toggle layers. SEL switches to Direct. |
| GLO → MIDI LEARN | Open with OCT+. Turn SELECT to a target, press OCT+ and move a MIDI controller. | OCT- cancels learning. ENV clears the selected assignment. |
| ARP · Fill | Start drums, turn ALGORITHM and tap REC. | A two-step fill plays on the last two steps of the next bar. Tap REC again before the bar to cancel. |
| SEQ · Drums | Press ALL with no lanes muted, then press it again. | All lanes mute together. If any are muted, ALL clears the mutes. |
| MAP | Press SEL for STATIC VIEW. Tap REC to open Scope. | Audio continues. Press SEL again for LIVE VIEW. |
| MAP · Motion | Hold REC to adjust motion. | Turn SELECT and ALGORITHM to assign X and Y. Release REC to return. |
| SAVE | Use SELECT for MAIN SAVE or CITY BACKUP. Turn ALGORITHM to change scope or action. | OCT+ opens the review. Check the city and action, then confirm with OCT+ or cancel with OCT-. |

**MAIN SAVE** defaults to all cities. Autosave normally waits for 33 seconds of silence. CURRENT CITY leaves other edits in memory and pauses autosave. Use ALL CITIES to keep the whole set and resume autosave. Resetting all cities clears a city-only pause. A pending change to the project format still needs an explicit ALL CITIES save. **CITY BACKUP** uses the former POINT 2 slot. Check the displayed name before replacing, loading or deleting the copy. A USB backup of the main set excludes that copy.

## Try the editor first

Open the standalone [City Designer](backup.html) in a modern browser. Save the raw HTML locally to work offline. Start with a factory set or open a copy of a backup. New sets already show project controls. For imported MGR6 backups, choose **Enable MGR7 for this set** to convert a local copy. This affects only the open tab until export or device transfer.

1. Add a city. Newly created cities pick deterministic variations for each layer. Loading an existing set preserves its variation choices.
2. Choose a layer. **Next variation** cycles through its eight banks. Use **Copy pattern** and **Paste pattern** to copy drum hits or manual melodic overrides. Auto notes use the destination city's generator.
3. Choose **Instrument** to store tone, modes, mix, FX and EQ for one layer. When both sets use MGR7 the preset also recalls that layer's routes and envelope. **Full backup** saves the entire set. The library uses browser storage, which can disappear when you clear site data. Export JSON for a portable copy.
4. Choose **1, 2, 4, 8 or 16 bars**. Render the mix, one instrument or all six synth stems. With **All six stems**, download the ZIP or pick individual files. Each audio link downloads a stereo 44.1 kHz, 16-bit WAV. Each render starts a fresh instance of the firmware's C engine, keeps all six generators running and isolates the chosen strip. Effects and compression run per print. Summed stems can differ from the master. The file ends at the bar boundary.
5. **Export MIDI** writes note starts for Bass, Pluck, Lead and Sparks plus drum hits on channel 10. Lead and sequenced Bass gates follow ties, rests and retriggers. Other gates approximate articulation. Every bar lasts exactly 1,920 MIDI ticks at 480 PPQN. Amb, auxiliary shaker, slide curves and effects are audible in WAV. MIDI is intended for editing in a DAW. Offline rendering uses full-rate drums and the normal 11.025 kHz mixer. An enabled XY path runs during export.

**Import WAV** adds a local backing track to Offline export. Choose uncompressed mono or stereo PCM (8, 16, 24 or 32 bits) or 32-bit float WAV at 8–192 kHz, up to 60 seconds and 64 MiB. The browser converts it to 44.1 kHz and duplicates mono to both channels. Set the level, choose **Once** or **Loop** and press **Render WAV**. Playback starts at beat one at the file's original speed. Once pads short takes with silence. Loop repeats at the end of the file. Both stop at the selected bar boundary.

- **Mix** adds the track after the synth render. Check the clipped-frame count and reduce the WAV level if needed.
- **Backing** prints the imported audio alone. **All seven stems** adds it to the six instrument files in one ZIP. All files start together and have the same length. This export uses the browser engine and excludes live FM-1 voices, the hardware Sample clip and radio.
- The backing track follows the open tab across city changes. MIDI, JSON, device transfers and comparisons exclude it. Choose **Remove WAV** to return to the six instruments. To audition a file through the FM-1, use [Radio on the instrument](stations.md#local-audio).

## Try the Phrase bank

| Prisma · 13 | Classic · 13 |
| --- | --- |
| ![Prisma Phrase](screens/prisma-phrase.png) | ![Classic Phrase](screens/classic-phrase.png) |

**On the FM-1** hold FX and turn SELECT to STUDIO, then turn SELECT to **13 · PHRASE**. Start with an unused variation. Enable the Lead and Pluck layers and select Groove. Start with knob 1 on **4 BAR**, knob 2 on **AUTO**, knob 3 at **86** and knob 4 at **85**. The settings are temporary in MGR6.

**In City Designer** enable MGR7 in a local copy. Select **Try Lead**, then **Compare off / on**. This renders two mixes without touching the device. Play either loop. Starting the other player moves its playhead to the current position. The score follows the active loop, with Bass in blue, Lead in mint and Pluck in amber. Bass and Lead bars show gate duration and Pluck marks show attacks. New edits take effect on the next render. **Reset phrasing** clears all four settings. Undo restores them.

| Control | What to listen for |
| --- | --- |
| Knob 1 · Lead cycle | Off keeps the existing generator. Choose 4, 2 or 1 bar. The full cycle plays a motif, answers it, varies it and resolves to the root. |
| Knob 2 · Density | Auto or 100 plays the scored pattern. At 1–99%, repeatable thinning leaves more space and keeps downbeats and the final resolution. |
| Knob 3 · Accent | Turn up to soften weaker subdivisions relative to the downbeat. |
| Knob 4 · Pluck reply | Turn up to answer Lead gaps on steps 7 and 15. The reply can replace an automatic Pluck hit. Zero preserves the original Pluck pattern. |

The Lead sound origin selects the motif. Intro thins it, Tension adds an anticipation and Peak adds pickup notes. A manual note, rest or tie overrides Auto on its lane. Alien Lead retains its own generator. These controls apply across the set. No extra step records are allocated.

## Try Bass and Synth

| Prisma · 14 | Classic · 14 |
| --- | --- |
| ![Prisma Bass and Synth](screens/prisma-synth.png) | ![Classic Bass and Synth](screens/classic-synth.png) |

**On the FM-1** start on Búzios with Bass and Lead enabled. Hold FX, turn SELECT to STUDIO and release FX. Turn SELECT to bank 14. Set the controls below, play Groove and switch scenes. Try four bars before shortening the cycle. Use HOLD mode for Bass. ALIEN keeps its own note generator.

| Control | Starting value | Listen for |
| --- | ---: | --- |
| Knob 1 · Bass cycle | 4 BAR | The sound origin selects one of 19 motifs. A cycle of four, two or one bar follows the scene. OFF restores the previous generator. |
| Knob 2 · Glide | 72 | Connected attacks glide. A rest breaks the slide. |
| Knob 3 · Bass body | 82 | Blend in the fundamental. Compare with zero on the same pattern. |
| Knob 4 · Lead triangle | 88 | Soften the Lead waveform without changing its note sequence. |

**In City Designer** choose **Try Lead**, **Try Bass / Synth**, then **Compare both banks**. The first four-bar take bypasses banks 13 and 14. The second uses the current settings. Each bank also has its own comparison button that leaves the other bank unchanged. Both takes share the city, scene, swing, tempo and step edits. Start the other player to follow the same position in the loop. The score and caption follow playback.

**Compare scenes** works on both MGR6 and MGR7. In Offline export, choose different scenes for A and B, then render. Both use the full mix for four bars. Changing the comparison leaves the selected scene, saved patterns and project format untouched. Start with Groove and Tension in Babilônia or São Paulo. Listen for differences in drums and accents when the Bass attacks line up.

**Match loop levels** attenuates the louder player to the lower RMS at render time. Uncheck and render again to compare original levels. WAV downloads always contain the original levels. All comparisons run locally and leave the open set unchanged. The project controls show the bank and knobs 1–4 numbers used by the FM-1.

## Install and verify

Follow the [installation and recovery guide](install.md). Keep the original backup before converting the main save.

## Step memory and migration

**1.0.0, 0.9.6 and 0.8.5.** Blank flash starts a new MGR7 project. A readable legacy main save opens in memory with 64 records and autosave paused. Use **Back up last save** over USB while stopped to retain the original MGR6 bytes. Keep your pre-update backup separately. The first conversion requires **MAIN SAVE → ALL CITIES** and confirmation. A reset, silence or a city backup cannot authorize conversion. If an interrupted write leaves a damaged sector, export the readable set and stop. Do not erase it.

**0.8.2.** This older version starts in MGR6 with 16 records. SYSTEM knob 1 enables 48 additional temporary records. Knob 2 arms MGR7 and pauses autosave until a full save.

**RC2 labels.** CITIES means MGR6. PROJECT means MGR7. Turn SELECT for the format identifier. On RC2, knob 2 arms project mode and pauses autosave until you save all cities. RC3 opens in project mode automatically on writable flash.

A melodic record holds four adjacent steps. A drum shape, rule or lock uses one record. Toggling drum hits only changes masks. MGR7 includes 24 routes, six envelopes, twelve tuning offsets, four mute groups and 56 Studio values. SYSTEM shows free records in 0.8.5. The sequencer has 16 steps.

Once converted, saving a single city preserves other rows and project controls, then pauses autosave. Save all cities to resume. CITY BACKUP restores one city and its edits. A main USB restore preserves that separate backup. Undo history, the clipboard, drafts and playback phase are temporary.

If an autosave is already writing, stop playback and let it finish before trying the manual save again. An older write cannot approve a newer project conversion. If SAVE VERIFY FAIL appears, the affected pair stays write-protected until the next boot scan. Keep power connected and export readable edits first.

**Capacity.** Each flash payload holds 4,072 bytes. The editor shows how many bytes the compressed MGR7 data needs, including headers and extensions. The same encoder counts and writes the bytes. If the size exceeds the limit, undo or simplify edits before export or transfer. An oversized project cannot be staged. Keep power on until you can export a verified copy.

| Controls in the project | Extension after the compressed base | First development build |
| --- | --- | --- |
| Banks 13 and 14 all zero | None | RC1 |
| Only bank 13 has nonzero settings, original cycles | PHR1 · 8 bytes | RC2 |
| Any bank 14 setting is nonzero, original cycles | PHR2 · 12 bytes including bank 13 | RC3 |
| Either cycle is City 4, 8 or 16 | PHR3 · 12 bytes for both banks | 0.8.5-rc2 |

**Rollback.** Firmware 0.8.1 and earlier cannot open MGR7. On 1.0.0, 0.9.6 or 0.8.5, follow the [two verified restores](#city-cycles) with an original MGR6 JSON before downgrading. Leave ALL CITIES untouched to avoid reconversion. Reboot, verify and export again. A separate MGR7 CITY BACKUP can still lock that slot on older firmware. Avoid downgrading with a newer backup in that slot. A main backup cannot restore a deleted city backup. Physical downgrade and recovery remain unverified.

## Studio and Live

| Skin | Studio | Live |
| --- | --- | --- |
| Prisma | ![Prisma Studio](screens/prisma-studio.png) | ![Prisma Live](screens/prisma-live.png) |
| Classic | ![Classic Studio](screens/classic-studio.png) | ![Classic Live](screens/classic-live.png) |

Hold FX and turn SELECT to COLOR or choose **MIXER → SEL → SPACE / FX** for Space. Confirm the menu choice with OCT+ on the unified build. In Studio, SELECT changes bank and knobs 1 through 4 edit the row values. Studio settings apply across the set. In MGR6 these are session controls.

| Bank | Knob 1 | Knob 2 | Knob 3 | Knob 4 |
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
- **Motion.** Use MAP for XY motion. Paths 0–5 select the original behavior, circle, ellipse, pendulum, smooth random or Lissajous. X destinations 0–3 select pan, filter, reverb or delay. Y swaps the first two. CYCLES counts complete paths in eight beats. Choose a custom path to hear the motion settings. Morph interpolates pan, filter, resonance and sends at scene or city changes. Pattern changes stay on bar boundaries.
- **Energy.** In Studio, knobs 1–4 set the extra intensity for Intro, Groove, Tension and Peak respectively. At zero there is no extra effect. Raising a value opens the filter, adds reverb and drive across all six layers and can add hat and percussion hits. Each drum scene has one shared value. Some generated parts also follow the scene.
- **Rhythm.** For a Euclidean draft try lane 4, five pulses, length 16 and rotation 2. In SEQ on Drums turn knob 1 to draft, knob 2 clockwise to preview and knob 3 clockwise to apply. Turn knob 2 left to cancel. Length zero restores the original draft. Accent and chance affect that lane during playback. Zero chance control leaves all hits eligible.
- **Editing.** In SEQ release the step, then tap REC to undo and SEL to redo while redo history is available. Six gestures are retained. Switching sets invalidates history. The editor keeps up to 32 changes per loaded set.
- **Sound.** Filter 0–2 selects classic, TPT or four-pole ladder. Room 1 selects a four-delay feedback network. HOLD uses its own deterministic sequence. Sync sets one cycle per 1–8 beats across periodic modulation routes. Zero restores per-route rates in tenths of a hertz. Lookahead adds 44 or 88 frames at 44.1 kHz.
- **Levels.** The bar counter follows the audible step through step 16. LAYER AT FULL SCALE flags an individual layer at its meter limit. MASTER LIMITER ACTIVE signals soft limiting on the combined output. Check the processor guard in the mixer for reduced processing. Under load the firmware may reduce drum rate, fade the room, simplify EQ and modulation updates, and bypass optional smoothing and dither. With lookahead it retains the selected delay and uses fixed attenuation. The emergency tier suspends Amb widening and master tone controls while retaining trim.

## Physical checks

Follow the [hardware checklist](hardware.md) using the release version and checksum above. Compare all three skins, cold start, first key, HOME safe mode, SEQ, Studio, Live, MIDI, backups and power cycles. Run six layers for 30 minutes with scene changes, rolls and Scope. Record the starting and ending LATE BLOCKS counters, peak microseconds, device revision, flash ID and any audible clicks. Compare USB and analog captures separately. Never interrupt an actual flash write to reproduce a simulated fault.
