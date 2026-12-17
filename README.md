# MDMA for M-VAVE FM-1

[![Build and tests](https://github.com/mdmarinato/MDMA/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/mdmarinato/MDMA/actions/workflows/ci.yml)
[![Firmware download](https://github.com/mdmarinato/MDMA/actions/workflows/live.yml/badge.svg?branch=main)](https://github.com/mdmarinato/MDMA/actions/workflows/live.yml)

Play six sound layers on the M-VAVE FM-1. Each city stores its own sounds, settings and four drum scenes. Switch scenes, mute individual drums and shape a 16-step pattern while it plays.

**[Play MDMA in FM-1 Emu](https://joakimeriksson.github.io/fm1-emu/?package=https%3A%2F%2Fraw.githubusercontent.com%2Fmdmarinato%2FMDMA%2F69382d4fcd066850598ab26030126efa0f5dff74%2Fdownloads%2Flab%2Fmdma-0.7.0.fwsc&name=MDMA%200.7.0%20Lab&mhz=100)** · [Controls](docs/controls.md) · [Guides](docs/README.md) · [Roadmap](docs/roadmap.md)

| Version | Use | Start here |
| --- | --- | --- |
| [0.7.0 lab](downloads/lab/README.md) | Emulator only, 100 MHz recommended | [Modulation, envelopes and Scope](docs/lab.md) |
| [0.6.2 pre-release](downloads/v0.6.2/README.md) | Hardware evaluation | [Installation](docs/install.md) · [Reset warning](docs/backup.md#reset-warning-for-062) |
| [0.5.7 stable](downloads/v0.5.7/README.md) | Latest regular release | [Downloads](https://github.com/mdmarinato/MDMA/releases/tag/v0.5.7) |

## First groove

1. Open the emulator link above and press **Start**. Press **HOME** until **LIST** appears.
2. Turn **PRESETS** to choose a city. With all layers off, press **PLAY/STOP** to start DRUMS and BASS. The second black key selects GROOVE.
3. Tap **EDIT**, release it and press **REC** for MATRIX. Press **REC** again to cycle through the lab pages. **HOME** returns to LIST.

| Modulation | Envelope | Scope |
| --- | --- | --- |
| ![Matrix on bass](docs/screens/lab-matrix.png) | ![Contour controls](docs/screens/lab-contour.png) | ![Live trace and spectrum](docs/screens/lab-scope.png) |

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

[Build and test](docs/build.md) · [Measurements](docs/lab.md#emulator-results) · [Changelog](CHANGELOG.md) · [Contributing](.github/CONTRIBUTING.md) · [Firmware Hub](https://thefirmwarehub.com/firmware/mdma)

[Discussions](https://github.com/mdmarinato/MDMA/discussions) · [Report a bug](https://github.com/mdmarinato/MDMA/issues/new) · [Security and privacy](.github/SECURITY.md)

## Attribution and use

MDMA is an independent community firmware by [mdmarinato](https://github.com/mdmarinato), based on Dinghy and distributed under GPL-3.0-only. [License](LICENSE) · [Dinghy credits and third-party notices](https://github.com/zvenson/dinghy/blob/ea1b6bf5973b11f9b4b806d08155602aaa0b505e/LICENSING.md)
