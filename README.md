# MDMA for M-VAVE FM-1

Play six layers, switch between four scenes and edit patterns while the sequencer runs. Each city stores its own sounds, mix and patterns.

**[Play 0.8.1 in FM-1 Emu](https://joakimeriksson.github.io/fm1-emu/?package=https%3A%2F%2Fraw.githubusercontent.com%2Fmdmarinato%2FMDMA%2Fb2c789fd320e6fedaceb8779e250fe32d33ae815%2Fdownloads%2Fv0.8.1%2Fmdma-0.8.1.fwsc&name=MDMA%200.8.1&mhz=100)** · **[Download 0.8.1](https://github.com/mdmarinato/MDMA/releases/download/v0.8.1/mdma-0.8.1.fwsc)** · [Verify the download](docs/install.md#verify-the-download) · [Release notes](https://github.com/mdmarinato/MDMA/releases/tag/v0.8.1)

| Layer list | Stage map | Mixer |
| --- | --- | --- |
| ![List with Bass selected](docs/screens/prisma-home.png) | ![MAP showing pan and filter positions for six layers](docs/screens/prisma-map.png) | ![Mixer with six level meters](docs/screens/prisma-levels.png) |

**[Download 0.9.0-rc4 for testing](downloads/v0.9.0-rc4/mdma-0.9.0-rc4.fwsc)** · [New controls](docs/production.md#rc4-controls) · [FM-1 test guide](docs/production.md) · [Standalone City Designer](docs/backup.html) · [Measurements](docs/qualification.md) · [Work log](docs/progress.md)

Try [Bass / Synth](docs/production.md#try-bass-and-synth) and [Lead with Pluck replies](docs/production.md#try-the-phrase-bank) separately or together. City Designer shows the remaining save space and compares two scenes over four bars. The current release is 0.8.1. Keep an external MGR6 backup before installing the candidate or enabling MGR7.

## First groove

1. In the emulator, press **Start**. On the FM-1, press **HOME** until the six layers appear. Turn **PRESETS** to choose a city.
2. With all layers off, press **PLAY/STOP** to start drums and bass. Black keys **1–4** select Intro, Groove, Tension and Peak.
3. Press **HOME** for **MAP**. Turn **SELECT** to follow a layer. Press **HOME** again for **MIXER**, then once more to return to **LIST**.
4. Hold **EDIT** for help. Release it to return to the same screen.

## Working on the candidate

Run `make resume` for the current checkpoint and `make quick` for offline tests. See [the build guide](docs/build.md#short-edit-cycle) for focused checks, logs and full verification.

## Guides

| Task | Links |
| --- | --- |
| Update the FM-1 | [Back up cities first](docs/backup.md) · [Install over USB](docs/install.md#install-over-usb) · [Recovery](docs/install.md#recovery) |
| Find a control | [Screen guide](docs/screens.md) · [Keys and knobs](docs/controls.md) · [Skins](docs/skins.md) |
| Play live | [Drum mutes](docs/performance.md#choose-any-combination-of-drums) · [ARP](docs/screens.md#arpeggiator) · [MIDI](docs/performance.md#midi) |
| Design a sound | [City Designer](https://github.com/mdmarinato/MDMA/releases/download/v0.8.1/MDMA-City-Designer-0.8.1.html) · [Melodies](docs/performance.md#edit-a-melody) · [Modulation](docs/lab.md#modulation-and-tuning) |

[All guides](docs/README.md) · [Releases](downloads/README.md) · [Changelog](CHANGELOG.md) · [Roadmap](docs/roadmap.md) · [Build and test](docs/build.md)

## Attribution and use

Independent firmware by [mdmarinato](https://github.com/mdmarinato), based on [Dinghy](https://github.com/zvenson/dinghy). [GPL-3.0-only](LICENSE) · [Third-party notices](https://github.com/zvenson/dinghy/blob/ea1b6bf5973b11f9b4b806d08155602aaa0b505e/LICENSING.md)
