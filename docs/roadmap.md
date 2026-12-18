# MDMA roadmap

[Current release](../downloads/v0.8.2/README.md) · [Changelog](../CHANGELOG.md) · [Build and test](build.md) · [FM-1 checklist](hardware.md)

**Current checkpoint.** [0.8.2](production.md) brings together save protection, the performance tools, Studio, optional MGR7 projects, two revised skins and offline export. [Qualification](qualification.md) records the software results. [Device checks](hardware.md) remain open.

## Current test branch

[Live control decisions and device tests](live-controls.md) cover manual scenes, sound editing in MIXER and the new button layout.

**0.8.5-rc3 is in development.** Try the [four live controls and pattern transfers](production.md), check the remaining edit slots in SYSTEM and compare the saved and live backups. Blank flash starts in MGR7. Existing MGR6 sets require a confirmed full save to convert. Keep 0.8.2 as the public version until [device tests](hardware.md) are complete.

- Make playing and switching patterns easy without leaving the instrument. Keep technical meters in SYSTEM.
- Keep upgrades reversible. Check a saved snapshot and a live export side by side before conversion.
- Measure real-time audio after changes to controls or the display. Preserve the 10% margin at 60 MHz and 20% at 100 MHz.

### Ideas for the next session

1. **Audition on the FM-1.** Hold a copied pattern over the current bar. Release to return to the original, or confirm to keep it as one undoable action.
2. **Project comparison.** Compare a saved JSON with the live export offline. List changed cities, patterns and Studio banks before restoring.
3. **Performance takes.** Record a short sequence of scene switches and gestures in RAM. Replay it at the next bar and export the take from City Designer. Measure RAM and timing before choosing a persistent format.

### Previous checkpoint

[0.8.5-rc2](../downloads/v0.8.5-rc2/README.md) combines playback, City cycles, sound controls, MAP motion and save protection. The [work log](progress.md) records checkpoints 16–26. RC2 adds on-device timing measurements and storage fault tests. The public firmware stays at 0.8.2. Next, test the original set in MGR6, compare the new cycles and check the processor guard on the physical FM-1. Keep a separate backup. The original Firefox audio device and the original affected 0.6.2 save remain outstanding.

## Release plan

The first row is shipped. Later milestones describe follow-up work. The [changelog](../CHANGELOG.md) records what has shipped.

| Version | Focus | Expected outcome |
| --- | --- | --- |
| 0.8.2 | Save safety and controls | Protected saves, a shared display layout, Studio and project support. |
| 0.8.5 | In development | Check gesture controls, pattern transfers, City arrangements, mixer timing and project migration together. |
| Follow-up | Live performance | Simplify stage controls and make temporary edits visible. |
| 0.10.0 | Persistent projects | Validate MGR7 migration and rollback on physical units. |
| 0.11.0 | Production tools | Extend scene comparisons and stem export to complete arrangements. |
| 1.0.0 | Device validation | Verify sustained playback, storage, MIDI, recovery and distribution on physical units. |

## 0.8.2 baseline and original acceptance tests

The [four-bar comparison](qualification.md#four-bar-timing-and-accents) covers 16 recipes in each scene with common tempo, key and swing. With both banks enabled, Groove has 16 distinct Bass rhythms and 16 distinct Lead rhythms. Check the [performance controls](production.md#performance-controls) on both skins. The release includes independent Bass phrasing, editable glide and two timbre controls. Keep the new generators opt-in. The [MGR7 compatibility table](production.md#step-memory-and-migration) lists each extension.

| Order | Next test | Evidence to keep |
| --- | --- | --- |
| 1 | Protect the 60 MHz Studio margin before adding more DSP. Test the full 56-control workload with adaptive processing. | Unrounded peak below 90% of a block, zero late blocks and unchanged neutral PCM. |
| 2 | Use Compare scenes for Groove and Tension in Babilônia and São Paulo. Listen to both banks separately and together. | City, scene, layer and two level-matched loops. Keep manual notes and saved variations intact. |
| 3 | Check 0.8.2 on an FM-1 with an external MGR6 backup. Reproduce the original Firefox playback path. | [Device checklist](hardware.md), version, flash ID, audio interface, counters, rollback and USB results. |

Start with `make resume` and [focused checks](build.md#short-edit-cycle). Use the full suite before a handoff. The items below describe the longer-term scope.

## Acceptance criteria and follow-up

The original ten priorities remain the acceptance criteria. Steps 1–5 have automated coverage, including synthetic recovery. Steps 6–10 now have measurements and prototypes. Open items include the original 0.6.2 image, the reported Firefox device setup, physical playback and listening comparisons. The 0.8.5 trial combines work previously tracked under separate version numbers.

### Save safety · 0.8.2

A host simulation of 0.8.1 reproduced a data-loss risk. With one valid copy and one blank sector, a transient read failure during [slot selection](../firmware/src/storage.c) allowed the firmware to erase the valid copy. A simulated restart immediately after that erase found no valid main save. The frequency of this failure on hardware is unknown.

1. **Stop before erasing on a read error.** Distinguish failed reads from successfully read blank or invalid slots. If either copy is uncertain, abort the write. Require zero erases, unchanged bytes in both sectors and a successful reload of the last good set.
2. **Automate interruption tests in CI.** Cover both A/B orientations, the main save and all four POINT slots. Inject read, erase and write failures. Restart before and after erase, between pages, during partial writes and around the final commit. Verify that the old or fully committed new set survives.
3. **Verify recovery from 0.6.2.** Test a valid older sector beside an invalid newer one, including a record with a valid CRC and a step for a deleted city. Confirm that the user can export the last valid set while writes remain blocked. Preserve unknown flash contents. See the [reset warning](backup.md#reset-warning-for-062).
4. **Round-trip eight cities.** Fill all eight slots and the 16 persistent edit records. Export, reopen in City Designer, restore, restart and compare the cities and active selection. Check that saving one city leaves the others intact and that restoring the set preserves POINT.
5. **Strengthen build checks.** Check implicit function declarations in the host tests and the complete JieLi build. The platform supplies memory functions before storage is included. Keep the pinned build reproducible and verify the package checksum.

**Evidence so far.** A separate host probe recovered and exported the expected set at 19 boundaries of a normal save. The 16 incomplete page sequences blocked subsequent writes. A synthetic orphaned edit also allowed recovery of the older set. Repeat with an original 0.6.2 snapshot when available. Permanent regression tests now run in CI.

### Playback reliability · 0.8.5

6. **Increase timing margin.** Repeat all sixteen [emulator workloads](qualification.md#development-timing-and-memory) before and after each change. Target at least 10% worst-case headroom at 60 MHz and 20% at 100 MHz, with zero late blocks during playback and edits. Record peak time, changes in load protection and level-matched audio. Use 100 MHz for interactive evaluation.
7. **Investigate Firefox playback.** Reproduce the report on the original setup. Record host OS, browser version, emulator clock, audio device, sample rate and buffer settings. Compare browser starvation and short buffers with firmware late blocks using the same performance in a second browser.

The 0.8.1 emulator baseline met all 45,497 measured deadlines. The smallest margins were 3.65% at 60 MHz and 18.98% at 100 MHz. Reducing mix level alone cannot recover CPU time.

**Check the time and frequency units first.** The [mixer](../firmware/src/mdma_groove.c) runs once per four output frames. Review these two details before changing the sound.

- The [effect timer](../firmware/src/mdma_returns.c) counts 132,300 mixer ticks, about 12 seconds at 11.025 kHz. In a Búzios host test, a single delay send of 16,000 at 60 BPM still produced a peak of 239 out of 32,768 after three seconds. Measure the decay and idle CPU cost across recipes before shortening the timer. Test that quiet repeats survive and old echoes never return on restart.
- Document the DC blocker's approximately 27 Hz corner at the mixer rate. Make the [filter](../firmware/src/mdma_voice.c) sample rate explicit and check the delay low-pass, Acid and Sparks high-pass filters and drum cutoffs at each rate. Preserve existing tuning until sweeps and listening tests justify a change.

### Musical prototypes

8. **Measure each instrument.** Add sine sweeps and impulse tests to the [audio comparisons](../firmware/tests/compare-audio.mjs). Capture individual layers and full mixes. Record raw peaks before matching levels for listening. Compare bandwidth, aliasing, stereo phase and effect tails across load protection modes. Repeat the [timing tests](../firmware/tests/audio-budget.mjs) for each change.
9. **Compare the 16 recipes.** Start with the default Bass, Lead and Pluck phrases across all four scenes. Compare rhythm, rests, pitch intervals and accents independently of tempo and key. Apply new defaults only to newly generated cities. Replay saved sets to check compatibility.
10. **Prototype live controls.** Try adjustable kick ducking, scene energy macros and MAP XY motion independently. Compare sound, control response and worst-case timing against 0.8.1 before combining them.

## Feature scope

The following sections include proposed experiments. See the [candidate changelog](../CHANGELOG.md#in-development--085-rc3) for what is available in this build.

### City arrangements · 0.8.5

- Give each recipe its own bass movement, drum groove, lead responses, pluck rhythm, ambience and Sparks accents. Allow repeatable regeneration of one layer while retaining manual edits elsewhere.
- Shape Intro, Groove, Tension and Peak with a scene macro for filter, drum density, reverb and saturation. Keep manual control available.
- Add per-layer swing and repeatable timing and velocity variation. Start Euclidean patterns on drums and percussion with pulses, length, rotation, accents, probability, preview and undo. Evaluate Bass and Pluck next.
- Try transitions over a set number of bars using the [MAP controls](../firmware/src/mdma_stage.c). Interpolate continuous parameters such as pan, filter and sends. Switch pattern variations on bar boundaries to avoid stepping through unrelated patterns.
- Prototype tempo-synced sample and hold with its own random sequence. Enabling a modulation route must leave generated notes and drum patterns reproducible.

### Sound quality · 0.8.5

The 0.8.1 output runs at a nominal 44.1 kHz. The [lead](../firmware/src/mdma_lead.c) already processes its oscillators and filters at that rate before averaging four samples into the 11.025 kHz mix. The [drums](../firmware/src/mdma_drums.c) can run at full, half or quarter rate. The main mix uses linear interpolation, with a separate path for dry drum detail when available.

| Experiment | What to compare |
| --- | --- |
| High frequencies | Compare hi-hats and clicks at drum strides 1, 2 and 4. At stride 4 the filter cutoff is capped near 5.25 kHz. Try retaining high-frequency detail at full rate for hats first, then for the lead before averaging. Check phase alignment, aliasing and CPU cost. |
| Reconstruction | Compare linear interpolation with two half-band stages from 11.025 to 22.05 to 44.1 kHz. Measure imaging, passband loss and latency. A reconstruction filter cannot recover information lost during downsampling. |
| Processing rates | Trial 22.05 kHz for bass, delay and reverb individually before testing a faster mixer. Keep the existing PolyBLEP saws. Compare selective oversampling with the [current saturation residual](../firmware/src/mdma_qa.c) in normal and compact modes. |
| Dynamics | Measure clipping after the dry drum detail is added. Check gain staging and the existing compressor curves before trying 1–2 ms of limiter lookahead. Measure the added delay for live playing. |
| Expression | Extend kick ducking with adjustable source, targets, depth, attack, release and curve. Test optional velocity curves for external MIDI on Bass, Lead and Amb. Keep the FM-1 keys' fixed velocity and existing VEL routes compatible. |

After these comparisons, audition optional high-pass filtering, mono bass, drum transient shaping, a TPT state-variable filter, an acid ladder filter and a feedback delay network. Evaluate dither on quiet fades. Keep changes that improve listening results within the timing budget.

### Live performance

- Extend MAP's pan and filter controls with assignable XY destinations and tempo-synced paths. Try circular, elliptical, pendulum, smooth random and Lissajous motion. Evaluate motion recording later.
- Show the scene, levels, bar position and clipping in a legible stage view. Clarify unsaved changes, RAM-only edits, draft state and undo availability. Standardize labels and review tap and hold gestures for REC and LFO on both skins.

### Persistent projects · 0.10.0

- Verify the MGR7 format and downgrade path on physical devices. Keep MGR6 available, with clear feedback when temporary records exceed its 16 saved slots.
- Budget storage for additional edits, 24 modulation routes, envelopes, tuning, mute groups and instrument presets. Test pattern copy and paste, multi-level undo and redo, and expanded parameter automation.

### Production tools · 0.11.0

- Extend [City Designer](backup.md) with preset and backup management, macro and sidechain editing, and MIDI export.
- Prototype synchronized WAV exports of 1, 2, 4, 8 and 16 bars, including six individual stems. Evaluate offline rendering and verify USB capture on the device. Measure LUFS, true peak, spectrum and phase on the computer.
- For consistent recording quality, report any load protection changes during capture. Keep real-time protection active on the FM-1. Evaluate fixed full-quality processing offline where renders can take longer than playback.

## Physical FM-1 checks · 1.0.0

Only the 0.8.1 startup animation has user confirmation on a physical unit. Record results in the [hardware checklist](hardware.md) with the device revision, flash ID, previous version and firmware digest.

- Verify the first input during startup, HOME safe mode, both skins, upgrades, backup restoration, power cycling and recovery to the original firmware.
- Run all six layers for 30 minutes with scene changes, rolls, FX and Scope. Record maximum block time and require zero additional late blocks. Verify USB and TRS MIDI separately and compare level-matched analog captures.
- Check that the Firmware Hub download matches the published package. Review installation, recovery and control guides against the tested build.

## Maintenance

Split panel and display code by screen as those paths change. Keep control, screen and audio regression tests alongside each change. Measure startup CRC time before optimizing it. Consider tiled rendering only if device measurements show memory pressure.

MDMA by [mdmarinato](https://github.com/mdmarinato)
