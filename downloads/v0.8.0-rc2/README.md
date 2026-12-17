# MDMA 0.8.0-rc2 for M-VAVE FM-1

**Pre-release for hardware testing.** [0.7.7](https://github.com/mdmarinato/MDMA/releases/tag/v0.7.7) remains the stable version. Back up your cities before installing. Keep your previous firmware and the original JSON. POINT is separate.

[Play RC2 in FM-1 Emu](https://joakimeriksson.github.io/fm1-emu/?package=https%3A%2F%2Fraw.githubusercontent.com%2Fmdmarinato%2FMDMA%2Fv0.8.0-rc2%2Fdownloads%2Fv0.8.0-rc2%2Fmdma-0.8.0-rc2.fwsc&name=MDMA%200.8.0-rc2&mhz=100) · [Test checklist and measurements](https://github.com/mdmarinato/MDMA/blob/v0.8.0-rc2/docs/candidate.md) · [Controls](https://github.com/mdmarinato/MDMA/blob/v0.8.0-rc2/docs/controls.md) · [Screen guide](https://github.com/mdmarinato/MDMA/blob/v0.8.0-rc2/docs/screens.md)

## What to try

- **Scene keys.** While playing, tap INTRO, GROOVE, TENSION or PEAK. The display and LED follow each press immediately, as in 0.5.7. The last choice plays at the next bar. ARP chains keep their timing.
- **Layer switching.** Use OCT− and OCT+ in EDIT, MATRIX, CONTOUR and SEQ. Release any held step first. The tool stays open and the tempo stays fixed.
- **REC tools.** Tap EDIT, release it and press REC for MATRIX. Tap REC to advance or hold REC, turn SELECT and release to jump.
- **Two skins.** Hold REC in LIST for 600 ms or choose GLO → SKIN. Try GLO → PALETTE in the factory and generated cities. Restarting restores Prisma and AUTO.
- **Controls and storage.** Hold EDIT for a contextual key map. Check the new step marks, grouped GLOBAL settings, reset review and SAVE PAUSED indicator.

## Files

Use `mdma-0.8.0-rc2.fwsc` with the FM-1 updater. Verify the file against `SHA256SUMS` first. The test ZIP also contains an offline visual review, city comparison, test guide and measurement logs. The offline gallery contains static emulator captures.

Check for **V0.8.0-RC2** in SYSTEM. Report the skin, city, steps to reproduce and late block count. USB installation, screen readability, sustained playback and recovery still need a physical FM-1.
