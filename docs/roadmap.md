# MDMA roadmap

[Documentation](README.md) · [Build and test](build.md)

**Current milestone · 0.6.2 hardware evaluation**

The [0.6.2 pre-release](release-0.6.2.md) records the package, design references and test results for [PR #12](https://github.com/mdmarinato/MDMA/pull/12). The previous package is [0.5.7](../downloads/v0.5.7/README.md).

**Resume here.** Reproduce the 40-second six-layer stress case on a physical device first after backing up and checking the installation. Only 41.58 µs remained at the emulator peak. Record AUDIO MAX and guard status in MIXER → REC. Repeat with MIDI clock, scene changes and both skins during a sustained set. Listen for changes in cymbal brightness, note tails and room level as the guard enters and exits.

## 1. Reproduce the pre-release

- [x] Separate the FM-1 sources, platform patch, table generators and tests.
- [x] Verify the compiler archive and SDK inputs before compilation.
- [x] Run `make verify` to reproduce the 612,218-byte package and check its [SHA-256](../firmware/release.sha256).
- [x] Check both skins, all 64 drum mute combinations, saved data, MIDI and dense roll timing in the host and emulator suites.

## 2. Validate on a physical FM-1

Record the device revision, previous firmware, pre-release digest, host OS and result for each test. Keep original city backups private.

| Priority | Pending check | Evidence of success |
| --- | --- | --- |
| 1 | Back up and identify the device | Export the current cities. Confirm USB name `MDMA FM-1` and updater ID `FM-1_63620001` after the update. |
| 2 | Install and upgrade | Check a first installation and an upgrade from 0.5.7 separately. Verify cities and POINT after power cycling. |
| 3 | Perform a live set | Switch skins, mute and solo lanes, run chains and rolls, and check legibility from an angle. Record any dropouts and peak block time. |
| 4 | Exercise MIDI and flash | Check USB and TRS clock, learn a CC and restore JSON. Save one city and confirm other cities remain untouched after 33 seconds of silence and a restart. |
| 5 | Verify recovery | On a test device, confirm rescue mode and document return to stock firmware, including the exact revision. |

## 3. Before marking a build stable

- [ ] Record hardware results, resolve regressions and repeat the affected tests.
- [ ] Compare matched-level analog captures with 0.5.7. Investigate any clicks, lost steps or unexpected changes under load.
- [ ] Verify the tested digest against the public package, FM-1 Emu and Firmware Hub. If the binary changes, issue a new version and keep the existing package available.

[Installation and recovery](install.md) · [City backups](backup.md)

## 4. Five proposals after 0.6.2

1. **Mute groups.** Store a drum subset per scene and recall it on the next bar.
2. **Undo.** Keep one previous step, variation or chain in RAM so a performer can recover from a bad edit without stopping.
3. **Step capacity.** Prototype a versioned compact format and test migration from a full eight-city save.
4. **Clock diagnostics.** Measure incoming USB and TRS jitter, dropped pulses and transport recovery over a long set.
5. **Hardware listening tests.** Capture the analog output on the same FM-1 before and after each DSP change and compare level, noise and aliasing at matched gain.

These proposals are separate from the [0.6.2 pre-release](release-0.6.2.md).

MDMA by [mdmarinato](https://github.com/mdmarinato)
