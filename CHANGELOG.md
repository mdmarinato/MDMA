# MDMA changelog

[Install and verify](docs/install.md) · [Roadmap](docs/roadmap.md)

## 0.6.2 · in testing

- Reduced repeated mixer calculations, cached stereo pan per SPARKS hit and reduced idle work.
- Added checks for identical audio, menus and save data when switching skins, plus delay timing and effect tails.
- Smoothed bass retriggers and kick ducking and reduced effect buffer memory.

- Added per-lane drum mutes, solo, programmable steps, ARP, scene chains, A/B snapshots and MIDI learn.
- Added Prisma and updated Classic with shared controls, playback indicators and verified save feedback.
- Added the offline City Designer and fixed partial-save isolation and USB restore verification.
- Moved firmware modules and table generators into dedicated directories. Emulator tests now exercise the new package.
- Added single-unit MIX and FX adjustments, fixed EQ increments, bank labels, knob numbers, ARP status and GLOBAL prompts.
- Removed duplicate mono processing and added two load thresholds. The new stress test combines six layers, EQ, rolls, FX and a held tempo sweep.
- Matched the 0–40% swing range across the FM-1 and City Designer. Fixed tempo measurement on MIDI Continue and added cross-checks for malformed edit records.

[Release notes](docs/release-0.6.2.md) · [Controls](docs/controls.md) · [Native screens](docs/skins.md)

## 0.5.7

The FM-1 reports the USB product name `MDMA FM-1` and updater ID `FM-1_63620001`. Package integrity, the loader marker, USB identity, host controls and 608 pattern comparisons passed. USB detection, installation and upgrades on a physical FM-1 still need verification.

[Release notes](downloads/v0.5.7/README.md) · [Checksums](downloads/v0.5.7/SHA256SUMS) · [Downloads](https://github.com/mdmarinato/MDMA/releases/tag/v0.5.7)
