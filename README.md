# MDMA for M-VAVE FM-1

[![Build and tests](https://github.com/mdmarinato/MDMA/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/mdmarinato/MDMA/actions/workflows/ci.yml)
[![Latest stable release](https://img.shields.io/github/v/release/mdmarinato/MDMA?label=version)](https://github.com/mdmarinato/MDMA/releases/latest)
[![Project license, GPL-3.0-only](https://img.shields.io/badge/license-GPL--3.0--only-blue)](LICENSE)
[![Firmware download](https://github.com/mdmarinato/MDMA/actions/workflows/live.yml/badge.svg?branch=main)](https://github.com/mdmarinato/MDMA/actions/workflows/live.yml)

Play six layers, switch drum scenes and shape sounds while the sequencer runs. Prisma and Classic share the same controls, audio engine and save format.

[Quick start](#first-groove) · [Guides](docs/README.md) · [Developer setup](docs/build.md#short-edit-cycle) · [Contribute](.github/CONTRIBUTING.md) · [Security](.github/SECURITY.md)

**[Download MDMA 0.8.5](https://github.com/mdmarinato/MDMA/releases/download/v0.8.5/mdma-0.8.5.fwsc)** · **[Play in FM-1 Emu](https://joakimeriksson.github.io/fm1-emu/?package=https%3A%2F%2Fraw.githubusercontent.com%2Fmdmarinato%2FMDMA%2F247981dcddcd6500cc3b448b61ee31ad5dfc1d7b%2Fdownloads%2Fv0.8.5%2Fmdma-0.8.5.fwsc&name=MDMA%200.8.5&mhz=100)** · [Installation and recovery](docs/install.md) · [SHA-256](https://github.com/mdmarinato/MDMA/releases/download/v0.8.5/SHA256SUMS)

| Layer list | Stage map | Mixer |
| --- | --- | --- |
| [![Prisma layer list](docs/screens/prisma-home.png)](docs/controls.md) | [![Map with layer positions](docs/screens/prisma-map.png)](docs/screens.md) | [![Six mixer channels](docs/screens/prisma-mixer.png)](docs/performance.md) |

[Release notes](https://github.com/mdmarinato/MDMA/releases/tag/v0.8.5) · [City Designer](https://github.com/mdmarinato/MDMA/releases/download/v0.8.5/MDMA-City-Designer-0.8.5.html)

**Before updating**, [back up your cities](docs/backup.md) and keep the original JSON. Saving all cities on 0.8.5 can convert an older set to MGR7. Read the [rollback steps](docs/production.md#step-memory-and-migration) if you plan to return to 0.8.2.

## First groove

1. Press **Start** in the emulator. On the FM-1, use **HOME** to reach LIST. Turn **PRESETS** to choose a city.
2. With all layers off, press **PLAY** for drums and bass. Select a layer with **SELECT**, play white keys and use black keys **1–4** to change the drum scene.
3. Tap **EDIT** to shape the sound. Tap **FX** for effects or EQ. Hold **EDIT** and move the knobs for a temporary transition. Release to bring the mix back.
4. Press **HOME** for MAP and again for MIXER. **Hold GLO** for help on any page.

## Guides

| Task | Guide |
| --- | --- |
| Update the FM-1 | [Install and recover](docs/install.md) · [Downloads](downloads/README.md) |
| Find a control | [Keys and knobs](docs/controls.md) · [Screens](docs/screens.md) · [Prisma and Classic](docs/skins.md) |
| Play live | [Performance and MIDI](docs/performance.md) · [Modulation](docs/lab.md) |
| Edit and restore cities | [City Designer 0.8.5](https://github.com/mdmarinato/MDMA/releases/download/v0.8.5/MDMA-City-Designer-0.8.5.html) · [Backup and restore](docs/backup.md) · [Studio and projects](docs/production.md) |
| Check compatibility | [Software results](docs/qualification.md) · [Physical FM-1 checklist](docs/hardware.md) |

## Development

Run `make resume` for the current status, `make check` to verify downloads and guides, and `make quick` for offline tests.

[Build and test](docs/build.md) · [Source layout](docs/build.md#source-layout) · [Changelog](CHANGELOG.md) · [Roadmap](docs/roadmap.md)

## Support and security

[Ask a question](https://github.com/mdmarinato/MDMA/discussions) · [Report a bug](https://github.com/mdmarinato/MDMA/issues/new?template=bug_report.md) · [Contribute](.github/CONTRIBUTING.md) · [Security and privacy](.github/SECURITY.md)

## Attribution and use

Independent firmware by [mdmarinato](https://github.com/mdmarinato), based on [Dinghy](https://github.com/zvenson/dinghy). [GPL-3.0-only](LICENSE) · [Source and third-party notices](docs/licenses.md)
