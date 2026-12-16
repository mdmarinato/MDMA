# MDMA for M-VAVE FM-1

[![Build and tests](https://github.com/mdmarinato/MDMA/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/mdmarinato/MDMA/actions/workflows/ci.yml)
[![Firmware download](https://github.com/mdmarinato/MDMA/actions/workflows/live.yml/badge.svg?branch=main)](https://github.com/mdmarinato/MDMA/actions/workflows/live.yml)

**Performance firmware for the M-VAVE FM-1**

Play six sound layers with a 16-step drum sequencer. A city is a saved setup with its own sounds, settings and four drum scenes you can switch between while playing.

## Choose a release

| Version | Firmware | Checksum | Controls |
| --- | --- | --- | --- |
| [**0.5.7 · Stable**](https://github.com/mdmarinato/MDMA/releases/tag/v0.5.7) | [mdma-0.5.7.fwsc](https://github.com/mdmarinato/MDMA/releases/download/v0.5.7/mdma-0.5.7.fwsc) | [SHA256SUMS](https://github.com/mdmarinato/MDMA/releases/download/v0.5.7/SHA256SUMS) | [0.5.7 guide](https://github.com/mdmarinato/MDMA/blob/v0.5.7/docs/controls.md) |
| [**0.6.2 · Pre-release**](https://github.com/mdmarinato/MDMA/releases/tag/v0.6.2) | [mdma-0.6.2.fwsc](https://github.com/mdmarinato/MDMA/releases/download/v0.6.2/mdma-0.6.2.fwsc) | [SHA256SUMS](https://github.com/mdmarinato/MDMA/releases/download/v0.6.2/SHA256SUMS) | [0.6.2 guide](docs/controls.md) |

[Back up your cities](docs/backup.md) before updating. Follow the [installation and verification guide](docs/install.md) for either version. Physical FM-1 installation and upgrade tests are still pending.

## Try 0.6.2 in your browser

**[Play MDMA 0.6.2 in FM-1 Emu](https://joakimeriksson.github.io/fm1-emu/?package=https%3A%2F%2Fraw.githubusercontent.com%2Fmdmarinato%2FMDMA%2Fv0.6.2%2Fdownloads%2Fv0.6.2%2Fmdma-0.6.2.fwsc&name=MDMA%200.6.2&mhz=100)** · [Release notes](docs/release-0.6.2.md)

1. Press **Start** in the emulator. The link loads the pre-release at 100 MHz.
2. On the virtual FM-1, press **HOME** until you see **LIST**. Turn **PRESETS** to choose a city.
3. With all layers off, press **PLAY/STOP** to start DRUMS and BASS. Tap the second black key to switch to GROOVE.

## Play live

| Prisma | Classic |
| --- | --- |
| ![Prisma drum sequencer](docs/screens/prisma-drums.png) | ![Classic drum sequencer](docs/screens/classic-drums.png) |

In 0.6.2, open **SEQ → DRUMS**. Use black keys 5–10 to mute individual lanes. Hold **LFO** and tap a lane to isolate it. Release LFO and add any other lanes. Black key 11 restores all six. **REC** on LIST switches skins without changing the performance.

[Live performance](docs/performance.md) · [Compare skins](docs/skins.md) · [MIDI](docs/performance.md#midi)

## Back up and restore cities

Download [City Designer for 0.6.2](https://github.com/mdmarinato/MDMA/releases/download/v0.6.2/MDMA-City-Designer-0.6.2.html) and open the HTML file in your browser to edit cities offline. Keep your original JSON file. Restoring a set replaces the main save and deletes any cities missing from the new set. The separate POINT save stays intact.

[Backup and restore guide](docs/backup.md) · [Recovery](docs/install.md#recovery)

## Project

[Firmware Hub](https://thefirmwarehub.com/firmware/mdma) · [Build and test](docs/build.md) · [Roadmap](docs/roadmap.md) · [Changelog](CHANGELOG.md) · [Contributing](.github/CONTRIBUTING.md)

## Support

[Discussions](https://github.com/mdmarinato/MDMA/discussions) · [Report a bug](https://github.com/mdmarinato/MDMA/issues/new) · [Security and privacy](.github/SECURITY.md) · [Documentation](docs/README.md)

## Attribution and use

MDMA is an independent community firmware by [mdmarinato](https://github.com/mdmarinato), based on Dinghy and distributed under GPL-3.0-only. [License](LICENSE) · [Dinghy credits and third-party notices](https://github.com/zvenson/dinghy/blob/ea1b6bf5973b11f9b4b806d08155602aaa0b505e/LICENSING.md)
