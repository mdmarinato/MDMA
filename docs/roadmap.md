# MDMA roadmap

[Current 0.7.7 release](../downloads/v0.7.7/README.md) · [Previous 0.5.7 release](../downloads/v0.5.7/README.md) · [Visual guide](screens.md) · [Build and test](build.md)

**Testing 0.8.0-rc2.** Follow the [hardware checklist](candidate.md) for display, OCT navigation, playback and save checks before promoting 0.8.0. Version 0.7.7 remains stable. A player reported a successful installation of 0.6.2 on an FM-1. The [reset warning](backup.md#reset-warning-for-062) still applies to that version. The checks below distinguish emulator results from physical testing.

## Verified in software

- [x] Open ARP enabled, play a held chord, stop with the last black key and return from the EDIT help card on both skins.
- [x] Edit all six layers in City Designer. Check exported notes, tone, source, mixer, effects and EQ with both the 0.6.2 and 0.7.7 save decoders. Test Chromium at 360 and 1,100 CSS pixels.
- [x] Rebuild the [firmware](../downloads/v0.7.7/README.md) with `make verify`. Check the README download against the rebuilt bytes. Record static memory and pool usage.
- [x] Exercise six layers, EQ, rolls, effects, editing, 24 modulation routes and Scope. All [45,494 measured blocks](lab.md#emulator-results) met the deadline across ten runs at 60 and 100 MHz.
- [x] Verify both skins, partial redraws, all 64 drum mute combinations, solo and HOME startup. Confirm that changing skins preserves audio, menus and saved data.
- [x] Test modulation, contours, tuning, undo and mute groups. Keep 16 shared step records in MGR6 and 48 optional records in [session memory](lab.md#live-edits).
- [x] Test City Designer round trips, MIDI counters, flash ID checks, blocked writes and migration of a POINT from 0.5.7.
- [x] Reproduce the ALL CITIES failure with simulated flash. Confirm that a saved generated city with edited steps can be reset, saved and rebooted with three writable factory cities. Reject invalid records before staging writes.

## Next software priorities

1. **Protect existing saves.** Test recovery from a 0.6.2 snapshot with a valid older sector and an invalid newer one. Verify that users can export the last valid set and keep unknown flash contents intact. The current fix prevents new invalid writes and leaves damaged sectors untouched.
2. **Increase timing margin.** Investigate the 1.95% margin for Matrix and Scope and 1.68% for stress at 60 MHz. Repeat all ten workloads and compare peak time, late blocks and audio before and after each change. Use 100 MHz for interactive testing.
3. **Check browser playback.** Reproduce the reported Firefox audio overload on the original setup. Record host, browser, clock and audio settings alongside firmware timing and starvation counters.
4. **Differentiate city arrangements.** Compare generated bass, lead and pluck patterns across recipes. Evaluate distinct default arrangements on new cities while keeping older saves reproducible.

## Physical FM-1 validation

All checks below are pending. Record device revision, previous firmware, package digest, host OS and result for each test. Keep city backups private.

| Order | Test | Evidence to collect |
| --- | --- | --- |
| 1 | Backup and recovery | Export cities. On a test unit verify rescue mode and a return to the exact stock revision. |
| 2 | Installation and upgrades | Test a first installation and upgrades from 0.5.7 and 0.6.2. Confirm USB name, updater ID, cities and POINT after power cycling. |
| 3 | Storage and safe boot | Test HOME startup and write protection on each supported flash revision. Restore JSON, save one city and check the others after 33 seconds of silence and restart. Repeat the generated-city reset on disposable data. |
| 4 | Live performance | Switch skins, use arbitrary drum subsets, chains, rolls and scene changes. Check legibility, peak audio time, stack use and display transfer time. |
| 5 | MIDI and audio | Check USB and TRS clock, CC learn and timing under load. Compare level-matched analog recordings with 0.5.7 for clicks, lost steps, cymbal brightness, room tails, EQ and phaser changes. |

## Release and follow-up

- [ ] Resolve regressions, repeat affected checks and attach the hardware results to the release record.
- [ ] Before marking a build stable, compare the tested SHA-256 with the public download, FM-1 Emu and Firmware Hub. Publish changed binaries under a new version.
- [ ] For a future save format, test a full eight-city round trip before migrating extra step records or modulation settings.
- [ ] Evaluate tiled rendering if physical measurements show memory pressure.

[Historical timing baseline](release-0.6.2.md) · [Installation and recovery](install.md) · [Changelog](../CHANGELOG.md)

MDMA by [mdmarinato](https://github.com/mdmarinato)
