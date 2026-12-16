# MDMA for M-VAVE FM-1

[![Build and tests](https://github.com/mdmarinato/MDMA/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/mdmarinato/MDMA/actions/workflows/ci.yml)
[![Firmware download](https://github.com/mdmarinato/MDMA/actions/workflows/live.yml/badge.svg?branch=main)](https://github.com/mdmarinato/MDMA/actions/workflows/live.yml)

**Performance firmware for the M-VAVE FM-1**

Play six sound layers with a 16-step drum sequencer. A city stores your sounds, settings and four drum scenes for live switching.

**[Try MDMA 0.6.2 in FM-1 Emu](https://joakimeriksson.github.io/fm1-emu/?package=https%3A%2F%2Fraw.githubusercontent.com%2Fmdmarinato%2FMDMA%2Fb8d9eed26065ccfdd02da3e3ed9ee18817ebee76%2Fdownloads%2Fv0.6.2%2Fmdma-0.6.2.fwsc&name=MDMA%200.6.2&mhz=100)** · [Download firmware](https://raw.githubusercontent.com/mdmarinato/MDMA/b8d9eed26065ccfdd02da3e3ed9ee18817ebee76/downloads/v0.6.2/mdma-0.6.2.fwsc) · [SHA-256](https://raw.githubusercontent.com/mdmarinato/MDMA/b8d9eed26065ccfdd02da3e3ed9ee18817ebee76/firmware/release.sha256) · [Install and verify](docs/install.md) · [Controls](docs/controls.md)

**0.6.2 is a test build.** Physical installation and sustained playback on the FM-1 still need verification. [Back up your cities](docs/backup.md) before updating. [Test results](docs/release-0.6.2.md)

## First groove

1. Press **Start** in the emulator. The link loads the test build at 100 MHz.
2. On the virtual FM-1, press **HOME** until you see **LIST**. Turn **PRESETS** to choose a city.
3. With all layers off, press **PLAY/STOP** to start DRUMS and BASS. Tap the second black key to switch to GROOVE.

## Play live

**One firmware, two skins.** Press **REC in LIST** to switch between Prisma and Classic while playing. Only the display changes. The sound engine, menus, controls, MIDI mapping and saved cities stay the same. The FM-1 starts in Prisma.

| Prisma | Classic |
| --- | --- |
| ![Prisma drum sequencer](docs/screens/prisma-drums.png) | ![Classic drum sequencer](docs/screens/classic-drums.png) |

Open **SEQ → DRUMS**. Use black keys 5–10 to mute individual lanes. Hold **LFO** and tap a lane to isolate it. Release LFO and add any other lanes. Black key 11 restores all six.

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
