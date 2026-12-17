# MDMA roadmap

[Current 0.7.7 release](../downloads/v0.7.7/README.md) · [Previous 0.5.7 release](../downloads/v0.5.7/README.md) · [Visual guide](screens.md) · [Build and test](build.md)

## 0.8.0

- [x] Keep both skins and the existing ARP. Show the active scene, move diagnostics into GLO and simplify the mixer and REC tools.
- [x] Rebalance all six voices and measure [audio service time](lab.md#emulator-results) at 60 and 100 MHz.
- [ ] Complete the [physical checks](hardware.md) on the final binary. Record the SHA-256, device and results before publication.

## Next software priorities

1. **Protect existing saves.** Test recovery from a 0.6.2 snapshot with a valid older sector and an invalid newer one. Verify that users can export the last valid set and keep unknown flash contents intact. The current fix prevents new invalid writes and leaves damaged sectors untouched.
2. **Increase timing margin.** Target at least 10% worst-case headroom at 60 MHz. Repeat all ten workloads and compare peak time, late blocks and audio before and after each change. Use 100 MHz for interactive testing.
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
