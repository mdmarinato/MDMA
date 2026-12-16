# MDMA for M-VAVE FM-1

[![Build and tests](https://github.com/mdmarinato/MDMA/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/mdmarinato/MDMA/actions/workflows/ci.yml)
[![Firmware download](https://github.com/mdmarinato/MDMA/actions/workflows/live.yml/badge.svg?branch=main)](https://github.com/mdmarinato/MDMA/actions/workflows/live.yml)

Play six sound layers and a 16-step drum sequencer on the M-VAVE FM-1. Each city stores its own settings and four drum scenes for live switching.

**[Play MDMA 0.6.2 in FM-1 Emu](https://joakimeriksson.github.io/fm1-emu/?package=https%3A%2F%2Fraw.githubusercontent.com%2Fmdmarinato%2FMDMA%2Fv0.6.2%2Fdownloads%2Fv0.6.2%2Fmdma-0.6.2.fwsc&name=MDMA%200.6.2&mhz=100)** · [Download 0.6.2](https://github.com/mdmarinato/MDMA/releases/tag/v0.6.2) · [City Designer](https://github.com/mdmarinato/MDMA/releases/download/v0.6.2/MDMA-City-Designer-0.6.2.html)

Press **Start** in the emulator, then **PLAY/STOP** on the FM-1 to hear DRUMS and BASS. Tap the second black key for GROOVE. The firmware loads directly at 100 MHz.

**0.6.2 is a pre-release.** Physical FM-1 testing is pending. [Back up your cities](docs/backup.md) before installing. For the previous version, use [0.5.7](https://github.com/mdmarinato/MDMA/releases/tag/v0.5.7) and its [controls](https://github.com/mdmarinato/MDMA/blob/v0.5.7/docs/controls.md).

[Install and verify](docs/install.md) · [Controls](docs/controls.md) · [Live performance](docs/performance.md) · [Firmware Hub](https://thefirmwarehub.com/firmware/mdma)

## Play live

| Prisma | Classic |
| --- | --- |
| ![Prisma drum sequencer](docs/screens/prisma-drums.png) | ![Classic drum sequencer](docs/screens/classic-drums.png) |

In **SEQ → DRUMS**, black keys 5–10 mute individual lanes. Hold **LFO** and tap a lane to isolate it. Release LFO and add any other lanes. Black key 11 restores all six. **REC** on LIST switches skins without changing the performance.

<a name="back-up-and-restore-cities"></a>

[City backup and restore](docs/backup.md) · [Compare skins](docs/skins.md) · [Recovery](docs/install.md#recovery)

## Project

[Release notes](docs/release-0.6.2.md) · [Build and test](docs/build.md) · [Roadmap](docs/roadmap.md) · [Changelog](CHANGELOG.md) · [Contributing](.github/CONTRIBUTING.md)

## Support

[Discussions](https://github.com/mdmarinato/MDMA/discussions) · [Report a bug](https://github.com/mdmarinato/MDMA/issues/new) · [Security and privacy](.github/SECURITY.md) · [Documentation](docs/README.md)

## Attribution and use

MDMA is an independent community firmware by [mdmarinato](https://github.com/mdmarinato), based on Dinghy and distributed under GPL-3.0-only. [License](LICENSE) · [Dinghy credits and third-party notices](https://github.com/zvenson/dinghy/blob/ea1b6bf5973b11f9b4b806d08155602aaa0b505e/LICENSING.md)
