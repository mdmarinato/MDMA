# MDMA for M-VAVE FM-1

[![Build and tests](https://github.com/mdmarinato/MDMA/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/mdmarinato/MDMA/actions/workflows/ci.yml)
[![Firmware download](https://github.com/mdmarinato/MDMA/actions/workflows/live.yml/badge.svg?branch=main)](https://github.com/mdmarinato/MDMA/actions/workflows/live.yml)

Play six sound layers and a 16-step drum sequencer on the M-VAVE FM-1. Each city stores its own settings and four drum scenes for live switching.

**[Play MDMA 0.5.7 in FM-1 Emu](https://joakimeriksson.github.io/fm1-emu/?package=https%3A%2F%2Fraw.githubusercontent.com%2Fmdmarinato%2FMDMA%2Fmain%2Fdownloads%2Fv0.5.7%2Fmdma-0.5.7.fwsc&name=MDMA%200.5.7&mhz=100)**

Start the emulator to enable audio. The latest stable package is preselected. No hardware or manual file upload is required.

**[Open Firmware Hub](https://thefirmwarehub.com/firmware/mdma)** · **[Download MDMA 0.5.7](https://github.com/mdmarinato/MDMA/releases/download/v0.5.7/mdma-0.5.7.fwsc)**

[Install and verify](docs/install.md) · [Stable controls](https://github.com/mdmarinato/MDMA/blob/v0.5.7/docs/controls.md) · [Build and test](docs/build.md) · [Release notes](https://github.com/mdmarinato/MDMA/releases/tag/v0.5.7)

## 0.6.0 candidate

[Roadmap](docs/roadmap.md) · [Build instructions](docs/build.md)

Run `make doctor` and then `make verify` on Linux to compile and verify `build/mdma-0.6.0.fwsc`.

[Candidate notes](docs/release-0.6.0.md) · [Performance controls](docs/performance.md) · [Compare skins](docs/skins.md) · [City Designer](docs/backup.md)

| Prisma | Classic |
| --- | --- |
| ![Prisma drum sequencer](docs/screens/prisma-drums.png) | ![Classic drum sequencer](docs/screens/classic-drums.png) |

In **SEQ → DRUMS**, black keys 5–10 mute individual lanes. Hold **LFO** and tap a lane to isolate it. Release LFO and add any other lanes. Black key 11 restores all six. **REC** on LIST switches skins without changing the performance.

## Quick start for the stable release

1. [Back up your cities](docs/backup.md) if you already use MDMA.
2. [Verify the firmware and install it](docs/install.md) on the FM-1.
3. Open the [stable controls guide](https://github.com/mdmarinato/MDMA/blob/v0.5.7/docs/controls.md) to switch layers and drum scenes.

<a name="back-up-and-restore-cities"></a>

[City backup and restore](docs/backup.md) · [Recovery](docs/install.md#recovery)

Restoring a backup replaces the main city save. POINT uses a separate save.

## Verify and contribute

[Changelog](CHANGELOG.md) · [Roadmap](docs/roadmap.md) · [Contributing](.github/CONTRIBUTING.md)

[Release files](downloads/v0.5.7/README.md) · [Checksums](downloads/v0.5.7/SHA256SUMS)

## Support

[Discussions](https://github.com/mdmarinato/MDMA/discussions) · [Report a bug](https://github.com/mdmarinato/MDMA/issues/new) · [Security and privacy](.github/SECURITY.md) · [Documentation](docs/README.md)

## Attribution and use

MDMA is an independent community firmware by [mdmarinato](https://github.com/mdmarinato), based on Dinghy and distributed under GPL-3.0-only. [License](LICENSE) · [Dinghy credits and third-party notices](https://github.com/zvenson/dinghy/blob/ea1b6bf5973b11f9b4b806d08155602aaa0b505e/LICENSING.md)
