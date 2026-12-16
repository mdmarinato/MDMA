# MDMA roadmap

[Documentation](README.md) · [Build and test](build.md)

**Current milestone · 0.6.0 hardware evaluation**

The [published release](https://github.com/mdmarinato/MDMA/releases/latest) is 0.5.7. Development continues in [PR #12](https://github.com/mdmarinato/MDMA/pull/12). The [candidate notes](release-0.6.0.md) record the expected package and test evidence.

## 1. Reproduce the candidate

- [x] Separate the FM-1 sources, platform patch, table generators and tests.
- [x] Verify the compiler archive and SDK inputs before compilation.
- [x] Run `make verify` to reproduce the 612,218-byte package and check its [SHA-256](../firmware/candidate.sha256).
- [x] Check both skins, all 64 drum mute combinations, saved data, MIDI and dense roll timing in the host and emulator suites.

## 2. Validate on a physical FM-1

Record the device revision, previous firmware, candidate digest, host OS and result for each test. Keep original city backups private.

| Priority | Pending check | Evidence of success |
| --- | --- | --- |
| 1 | Back up and identify the device | Export the current cities. Confirm USB name `MDMA FM-1` and updater ID `FM-1_63620001` after the update. |
| 2 | Install and upgrade | Check a first installation and an upgrade from 0.5.7 separately. Verify cities and POINT after power cycling. |
| 3 | Perform a live set | Switch skins, mute and solo lanes, run chains and rolls, and check legibility from an angle. Record any dropouts and peak block time. |
| 4 | Exercise MIDI and flash | Check USB and TRS clock, learn a CC and restore JSON. Save one city and confirm other cities remain untouched after 33 seconds of silence and a restart. |
| 5 | Verify recovery | On a test device, confirm rescue mode and document return to stock firmware, including the exact revision. |

## 3. Publish after review

- [ ] Record hardware results, resolve regressions and repeat the affected tests.
- [ ] Review the candidate digest and release notes against the approved commit.
- [ ] Prepare the versioned download, SHA256SUMS, installation guide and release checks. Merge the approved changes and tag the tested commit.
- [ ] Publish the package and checksum. Verify the public download and update the README emulator link, stable controls and Firmware Hub links together.
- [ ] Open FM-1 Emu with the released package and confirm the correct version starts.

[Installation and recovery](install.md) · [City backups](backup.md)

## 4. Five proposals after 0.6.0

1. **Mute groups.** Store a drum subset per scene and recall it on the next bar.
2. **Undo.** Keep one previous step, variation or chain in RAM so a performer can recover from a bad edit without stopping.
3. **Step capacity.** Prototype a versioned compact format and test migration from a full eight-city save.
4. **Clock diagnostics.** Measure incoming USB and TRS jitter, dropped pulses and transport recovery over a long set.
5. **Hardware listening tests.** Capture the analog output on the same FM-1 before and after each DSP change and compare level, noise and aliasing at matched gain.

These proposals are separate from the [0.6.0 candidate](release-0.6.0.md).

MDMA by [mdmarinato](https://github.com/mdmarinato)
