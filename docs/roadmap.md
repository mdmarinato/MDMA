# MDMA roadmap

[Current release](../downloads/v0.8.1/README.md) · [Changelog](../CHANGELOG.md) · [Build and test](build.md) · [FM-1 checklist](hardware.md)

**Start here.** Protect the last valid save when a flash read fails. Reproduce the failure in a host test before changing the write path. Keep 0.8.1 available while testing candidates on separate branches.

## Release plan

The versions below are proposed milestones. The [changelog](../CHANGELOG.md) records what has shipped.

| Version | Focus | Expected outcome |
| --- | --- | --- |
| 0.8.2 | Save safety | Preserve the last good copy, recover older sets and verify backups. |
| 0.8.3 | Playback reliability | Increase processing headroom and isolate Firefox audio dropouts. |
| 0.9.0 | City arrangements | Give the 16 recipes distinct musical identities while preserving existing sets. |
| 0.9.1 | Sound quality | Improve clarity and dynamics within the measured audio budget. |
| 0.9.2 | Live performance | Extend MAP, simplify stage controls and make temporary edits visible. |
| 0.10.0 | Persistent projects | Migrate existing cities safely and save more performance settings. |
| 0.11.0 | Production tools | Edit, measure and export arrangements from City Designer. |
| 1.0.0 | Device validation | Verify sustained playback, storage, MIDI, recovery and distribution on physical units. |

## Next priorities

Work through these ten steps in order. The last three establish measurements and prototypes for the 0.9 series.

### Save safety · 0.8.2

A host simulation of 0.8.1 reproduced a data-loss risk. With one valid copy and one blank sector, a transient read failure during [slot selection](../firmware/src/storage.c) allowed the firmware to erase the valid copy. A simulated restart immediately after that erase found no valid main save. The frequency of this failure on hardware is unknown.

1. **Stop before erasing on a read error.** Distinguish failed reads from successfully read blank or invalid slots. If either copy is uncertain, abort the write. Require zero erases, unchanged bytes in both sectors and a successful reload of the last good set.
2. **Automate interruption tests in CI.** Cover both A/B orientations, the main save and all four POINT slots. Inject read, erase and write failures. Restart before and after erase, between pages, during partial writes and around the final commit. Verify that the old or fully committed new set survives.
3. **Verify recovery from 0.6.2.** Test a valid older sector beside an invalid newer one, including a record with a valid CRC and a step for a deleted city. Confirm that the user can export the last valid set while writes remain blocked. Preserve unknown flash contents. See the [reset warning](backup.md#reset-warning-for-062).
4. **Round-trip eight cities.** Fill all eight slots and the 16 persistent edit records. Export, reopen in City Designer, restore, restart and compare the cities and active selection. Check that saving one city leaves the others intact and that restoring the set preserves POINT.
5. **Strengthen build checks.** Check implicit function declarations in the host tests and the complete JieLi build. The platform supplies memory functions before storage is included. Keep the pinned build reproducible and verify the package checksum.

**Evidence so far.** A separate host probe recovered and exported the expected set at 19 boundaries of a normal save. The 16 incomplete page sequences blocked subsequent writes. A synthetic orphaned edit also allowed recovery of the older set. Repeat with an original 0.6.2 snapshot when available. These probes still need permanent regression tests.

### Playback reliability · 0.8.3

6. **Increase timing margin.** Repeat all ten [emulator workloads](lab.md#emulator-results) before and after each change. Target at least 10% worst-case headroom at 60 MHz and 20% at 100 MHz, with zero late blocks during playback and edits. Record peak time, changes in load protection and level-matched audio. Use 100 MHz for interactive evaluation.
7. **Investigate Firefox playback.** Reproduce the report on the original setup. Record host OS, browser version, emulator clock, audio device, sample rate and buffer settings. Compare browser starvation and short buffers with firmware late blocks using the same performance in a second browser.

The 0.8.1 emulator baseline met all 45,497 measured deadlines. The smallest margins were 3.65% at 60 MHz and 18.98% at 100 MHz. Reducing mix level alone cannot recover CPU time.

### Musical prototypes · 0.9 series

8. **Measure each instrument.** Capture isolated layers and full mixes at matched levels. Compare bandwidth, aliasing, peaks, stereo phase and effect tails with load protection active and inactive. The nominal output is 44.1 kHz. The main mixer and effect returns run at 11.025 kHz.
9. **Compare the 16 recipes.** Start with the default Bass, Lead and Pluck phrases across all four scenes. Compare rhythm, rests, pitch intervals and accents independently of tempo and key. Apply new defaults only to newly generated cities. Replay saved sets to check compatibility.
10. **Prototype live controls.** Try adjustable kick ducking, scene energy macros and MAP XY motion independently. Compare sound, control response and worst-case timing against 0.8.1 before combining them.

## Feature scope

### City arrangements · 0.9.0

- Give each recipe its own bass movement, drum groove, lead responses, pluck rhythm, ambience and Sparks accents. Allow repeatable regeneration of one layer while retaining manual edits elsewhere.
- Shape Intro, Groove, Tension and Peak with a scene macro for filter, drum density, reverb and saturation. Keep manual control available.
- Add per-layer swing and repeatable timing and velocity variation. Start Euclidean patterns on drums and percussion with pulses, length, rotation, accents, probability, preview and undo. Evaluate Bass and Pluck next.
- Try gradual transitions between city parameters over a set number of bars before considering two simultaneous engines.

### Sound quality · 0.9.1

- Test higher internal rates one stage at a time. Compare 22.05 kHz for bass and delay, up to 44.1 kHz for lead and bright transients, and 11.025 versus 22.05 kHz for reverb. Keep changes that improve listening results within the timing budget.
- Build on the existing PolyBLEP saws, saturation processing and kick ducking. Test selective oversampling, configurable sidechain source, targets, depth, attack, release and curve.
- Review gain staging, optional high-pass filtering, mono bass and drum transient shaping. Compare a TPT state-variable filter, an acid ladder filter and a feedback delay network against the current sound. Evaluate dither on quiet fades before adding output processing.

### Live performance · 0.9.2

- Extend MAP's pan and filter controls with assignable XY destinations and tempo-synced paths. Try circular, elliptical, pendulum, smooth random and Lissajous motion. Evaluate motion recording later.
- Show the scene, levels, bar position and clipping in a legible stage view. Clarify unsaved changes, RAM-only edits, draft state and undo availability. Standardize labels and review tap and hold gestures for REC and LFO on both skins.

### Persistent projects · 0.10.0

- Design a versioned successor to MGR6 after the eight-city tests pass. Preserve old backups and document migration and downgrade limits. Today, 16 edit records persist and 48 optional records remain [session-only](lab.md#live-edits).
- Budget storage for additional edits, 24 modulation routes, envelopes, tuning, mute groups and instrument presets. Test pattern copy and paste, multi-level undo and redo, and expanded parameter automation.

### Production tools · 0.11.0

- Extend [City Designer](backup.md) with preset and backup management, macro and sidechain editing, and MIDI export.
- Prototype synchronized WAV exports of 1, 2, 4, 8 and 16 bars, including six individual stems. Evaluate offline rendering and verify USB capture on the device. Measure LUFS, true peak, spectrum and phase on the computer.

## Physical FM-1 checks · 1.0.0

Only the 0.8.1 startup animation has user confirmation on a physical unit. Record results in the [hardware checklist](hardware.md) with the device revision, flash ID, previous version and firmware digest.

- Verify the first input during startup, HOME safe mode, both skins, upgrades, backup restoration, power cycling and recovery to the original firmware.
- Run all six layers for 30 minutes with scene changes, rolls, FX and Scope. Record maximum block time and require zero additional late blocks. Verify USB and TRS MIDI separately and compare level-matched analog captures.
- Check that the Firmware Hub download matches the published package. Review installation, recovery and control guides against the tested build.

## Maintenance

Split panel and display code by screen as those paths change. Keep control, screen and audio regression tests alongside each change. Measure startup CRC time before optimizing it. Consider tiled rendering only if device measurements show memory pressure.

MDMA by [mdmarinato](https://github.com/mdmarinato)
