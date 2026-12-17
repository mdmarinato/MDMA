# MDMA changelog

[Install and verify](docs/install.md) · [Roadmap](docs/roadmap.md)

## 0.8.0 · hardware review

- Show the scene name on the layer list and one volume value in MIX. Move SYSTEM to GLO. Give the five REC tools descriptive names, usage hints and a power-off reminder.
- Rebalance the six layers, soften high peaks with a linked stereo knee and cache send gains and drone fades. Keep the ARP gestures and MGR6 layout.
- [Hardware checklist](docs/hardware.md) · [Emulator measurements](docs/lab.md#emulator-results)

## 0.8.0-rc2 · test build

- Restored immediate manual scene feedback on the display and key LEDs from 0.5.7. Audio and mute groups follow the bar boundary.
- Use OCT− and OCT+ to change layers within EDIT, MATRIX, CONTOUR and SEQ. A held step blocks the shortcut. Global REC tools ignore layer buttons.
- Tap REC to advance through tools or hold REC and turn SELECT to jump. In LIST, hold REC for 600 ms to switch skins.
- Choose SKIN and PALETTE in GLOBAL. Both skins use black backgrounds and 19 automatic city accents. Manual choices last until restart.
- See the active scene, layer state, variation, edited hits and storage warnings. Hold EDIT for the physical key map or contextual controls.
- Review the exact target before a delete or reset. Existing city files and the stable 0.7.7 download remain unchanged.

## 0.8.0-rc1 · internal test build

- Moved navigation hints into a two-column control list. Hold EDIT for 500 ms to see up to six controls for the current task. The overlay leaves review dialogs in place.
- Added live ARP key and gate indicators, mixer volume values and a shared transport indicator. Expanded the map, tone controls and melodic grid. Matrix now shows the rate in hertz.
- Added brief feedback for snapshots, chain edits, undo and verified saves. Flash warnings stay visible longer.
- Both skins share the same firmware, controls, audio engine and MGR6 data format. [Testing checklist](docs/hardware.md) · [Screen guide](docs/screens.md)

## 0.7.7 · stable

- ARP opens enabled. Hold EDIT for half a second to see shortcuts for the current page. [Visual guide](docs/screens.md)
- City Designer edits sound, source, mix, effects and EQ on all six layers. Added four melodic step editors and a variation selector for the whole melodic arrangement.

- Fixed ALL CITIES reset after step edits in generated cities. Saves, autosaves, reset writes and USB imports now validate the record before staging a write. [Advice for 0.6.2 users](docs/backup.md#reset-warning-for-062)
- Added 24 modulation slots, curved ADSR envelopes, pitch-class tuning, one-step undo, scene mute groups and optional RAM for 48 additional step records. MGR6 and the City Designer format stay unchanged.
- Added a waveform, 12 spectrum bands, stereo peaks, transport position, memory and clock diagnostics, and a HOME startup mode with city writes disabled.
- Reduced display transfers during live edits and added overload protection for drum bursts, EQ and phaser. Processing can change under load.
- Added build memory reports and emulator checks for editing, six-layer playback, matrix audio and safe boot. [Guide and results](docs/lab.md)
- [Download 0.7.7](downloads/v0.7.7/README.md). The earlier 0.6.2 pre-release remains in Git history.

## 0.6.2 · unpublished performance experiments

- Reduced repeated mixer calculations, cached stereo pan per SPARKS hit and reduced idle work.
- Added checks for identical audio, menus and save data when switching skins, plus delay timing and effect tails.
- Smoothed bass retriggers and kick ducking and reduced effect buffer memory.

[Historical measurements](docs/release-0.6.2.md)

## 0.6.2 · archived pre-release

- Added per-lane drum mutes, solo, programmable steps, ARP, scene chains, A/B snapshots and MIDI learn.
- Added Prisma and updated Classic with shared controls, playback indicators and verified save feedback.
- Added the offline City Designer and fixed partial-save isolation and USB restore verification.
- Moved firmware modules and table generators into dedicated directories. Emulator tests now exercise the new package.
- Added single-unit MIX and FX adjustments, fixed EQ increments, bank labels, knob numbers, ARP status and GLOBAL prompts.
- Removed duplicate mono processing and added two load thresholds. The new stress test combines six layers, EQ, rolls, FX and a held tempo sweep.
- Matched the 0–40% swing range across the FM-1 and City Designer. Fixed tempo measurement on MIDI Continue and added cross-checks for malformed edit records.

[Release notes](https://github.com/mdmarinato/MDMA/tree/v0.6.2/downloads/v0.6.2) · [Controls](https://github.com/mdmarinato/MDMA/blob/v0.6.2/docs/controls.md) · [Native screens](docs/skins.md)

## 0.5.7

The FM-1 reports the USB product name `MDMA FM-1` and updater ID `FM-1_63620001`. Package integrity, the loader marker, USB identity, host controls and 608 pattern comparisons passed. USB detection, installation and upgrades on a physical FM-1 still need verification.

[Release notes](downloads/v0.5.7/README.md) · [Checksums](downloads/v0.5.7/SHA256SUMS) · [Downloads](https://github.com/mdmarinato/MDMA/releases/tag/v0.5.7)
