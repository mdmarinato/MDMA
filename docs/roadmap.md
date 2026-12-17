# MDMA roadmap

[Documentation](README.md) · [Build and test](build.md)

**Current milestone · 0.7.0 emulator validation**

[Lab guide and measurements](lab.md) · [Public 0.6.2 download](../downloads/v0.6.2/README.md) · [Historical timing baseline](release-0.6.2.md)

## 1. Completed in software

- [x] Rebuild the lab package with `make verify` and measure static memory and pool usage.
- [x] Test six layers at 60 and 100 MHz, including dense rolls, EQ, FX and changes during playback. Measure the matrix and Scope together.
- [x] Update live controls with partial redraws. Test both skins and HOME startup in FM-1 Emu.
- [x] Add four routes per layer, contour, tuning, mute groups, undo and an opt-in RAM extension. Keep persistent data compatible.
- [x] Exercise MIDI interval counters, flash ID checks and write inhibition in software.

## 2. Validate on a physical FM-1

Hardware testing is deferred. Keep the lab image in the emulator until a hardware candidate is designated. Record the device revision, previous firmware, firmware digest, host OS and result for each test. Keep original city backups private.

| Priority | Pending check | Evidence of success |
| --- | --- | --- |
| 1 | Back up and identify the device | Export the current cities. Confirm USB name `MDMA FM-1` and the updater ID for the selected build (0.6.2 uses `FM-1_63620001`) after the update. |
| 2 | Install and upgrade | Check a first installation and an upgrade from 0.5.7 separately. Verify cities and POINT after power cycling. |
| 3 | Perform a live set | Switch skins, mute and solo lanes, run chains and rolls, and check legibility from an angle. Record any dropouts and peak block time. |
| 4 | Exercise MIDI and flash | Check USB and TRS clock, learn a CC and restore JSON. Save one city and confirm other cities remain untouched after 33 seconds of silence and a restart. |
| 5 | Verify recovery | On a test device, confirm rescue mode and document return to stock firmware, including the exact revision. |

## 3. Before marking a build stable

- [ ] Record hardware results, resolve regressions and repeat the affected tests.
- [ ] Compare matched-level analog captures with 0.5.7. Investigate any clicks, lost steps or unexpected changes under load.
- [ ] Verify the tested digest against the public package, FM-1 Emu and Firmware Hub. If the binary changes, issue a new version and keep the existing package available.

[Installation and recovery](install.md) · [City backups](backup.md)

## 4. Follow-up work

- Design a versioned city format for persistent extra records and modulation. Require a round trip from a full eight-city backup before enabling migration.
- Measure live stack use and display transfer time on hardware. Compare the full canvas with a tiled renderer only if memory pressure warrants it.
- Reproduce the stress case on a physical unit with USB and TRS clock, both skins and scene changes. Check cymbal brightness, room tails, EQ and phaser transitions. Record MIDI intervals and audio peak times.
- Check HOME on power-up, write protection and recovery on each supported flash revision.

MDMA by [mdmarinato](https://github.com/mdmarinato)
