# MDMA for M-VAVE FM-1

[![Build and tests](https://github.com/mdmarinato/MDMA/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/mdmarinato/MDMA/actions/workflows/ci.yml)
[![Latest stable release](https://img.shields.io/github/v/release/mdmarinato/MDMA?label=version)](https://github.com/mdmarinato/MDMA/releases/latest)
[![Project license, GPL-3.0-only](https://img.shields.io/badge/license-GPL--3.0--only-blue)](LICENSE)
[![Firmware download](https://github.com/mdmarinato/MDMA/actions/workflows/live.yml/badge.svg?branch=main)](https://github.com/mdmarinato/MDMA/actions/workflows/live.yml)

**[Download mdma-0.8.5.fwsc](https://github.com/mdmarinato/MDMA/releases/download/v0.8.5/mdma-0.8.5.fwsc)** · Stable 0.8.5 · [SHA-256](https://github.com/mdmarinato/MDMA/releases/download/v0.8.5/SHA256SUMS) · [Verify and install via USB](docs/install.md)

**Before updating**, [back up your cities](docs/backup.md) and keep the original JSON. Saving all cities on 0.8.5 can convert an older set to MGR7. Read the [rollback steps](docs/production.md#step-memory-and-migration) if you plan to return to 0.8.2.

Play six layers, switch drum scenes and shape sounds live on the M-VAVE FM-1. Prisma and Classic share the same controls, audio engine and save format.

[Quick start](#first-groove) · [Guides](docs/README.md) · [Developer setup](docs/build.md#short-edit-cycle) · [Contribute](.github/CONTRIBUTING.md) · [Security](.github/SECURITY.md)

| Layer list | Stage map | Mixer |
| --- | --- | --- |
| [![Prisma layer list](docs/screens/prisma-home.png)](docs/controls.md) | [![Map with layer positions](docs/screens/prisma-map.png)](docs/screens.md) | [![Six mixer channels](docs/screens/prisma-mixer.png)](docs/performance.md) |

## First groove

1. Press **HOME** to reach LIST. Turn **PRESETS** to choose a city.
2. With all layers off, press **PLAY/STOP** for drums and bass. Turn the **SELECT** encoder to choose a layer. Play white keys and use black keys **1–4** to change the drum scene.
3. Tap **EDIT** to shape the sound or **FX** for effects and EQ. Hold **EDIT** and turn **KNOB1** through **KNOB4** for a temporary transition. Release **EDIT** to bring the mix back.
4. Press **HOME** for MAP. Press the separate **SEL** button to switch views. Press **HOME** again for MIXER. Hold **GLO** for help.

## Guides

| Task | Guide |
| --- | --- |
| Update the FM-1 | [Install and recover](docs/install.md) · [Downloads](downloads/README.md) · [Release notes](downloads/v0.8.5/README.md) |
| Find a control | [Keys and knobs](docs/controls.md) · [Screens](docs/screens.md) · [Prisma and Classic](docs/skins.md) |
| Play live | [Performance and MIDI](docs/performance.md) · [Modulation](docs/lab.md) |
| Edit and restore cities | [Backup and restore](docs/backup.md) · [Studio and projects](docs/production.md) |
| Check compatibility | [Physical FM-1 checklist](docs/hardware.md) · [Software results](docs/qualification.md) |

## Optional tools

[City Designer](https://github.com/mdmarinato/MDMA/releases/download/v0.8.5/MDMA-City-Designer-0.8.5.html) · [Verify the editor](docs/install.md#verify-city-designer) · [Play in FM-1 Emu](https://joakimeriksson.github.io/fm1-emu/?package=https%3A%2F%2Fraw.githubusercontent.com%2Fmdmarinato%2FMDMA%2F247981dcddcd6500cc3b448b61ee31ad5dfc1d7b%2Fdownloads%2Fv0.8.5%2Fmdma-0.8.5.fwsc&name=MDMA%200.8.5&mhz=100)

## Development

**[Test MDMA 0.8.6-rc8](https://raw.githubusercontent.com/mdmarinato/MDMA/8e1481d019e5a0ccd7f447e8e5cdcbf22d94ee64/downloads/v0.8.6-rc8/mdma-0.8.6-rc8.fwsc)** · [Matching editor and test plan](downloads/v0.8.6-rc8/README.md) · [SHA-256](downloads/v0.8.6-rc8/SHA256SUMS)

Double-tap **GLO** to open Advanced. RC8 checks the power settings before Wi-Fi or Bluetooth starts, updates panel lighting and adds help to the local Radio player. [USB accessibility](docs/accessibility.md) remains available. Radio playback crashed on RC5 and RC7. Back up your project before testing and keep 0.8.5 for live sets.

[Archived MDMA 0.8.6-rc1](https://raw.githubusercontent.com/mdmarinato/MDMA/da372f4451f1e553d934e78250d12660f542e406/downloads/v0.8.6-rc1/mdma-0.8.6-rc1.fwsc) · [Before installing](downloads/v0.8.6-rc1/README.md) · [Verification and open checks](docs/release-review.md) · [Advanced mode notices](firmware/notices/README.md)

The RC1 download above restarts into Audio Router or Wi-Fi. Follow the [RC1 controls](docs/advanced.md#rc1-archive) for that file. Keep 0.8.5 for a live set.

[Hardware checklist](docs/hardware.md)

For [Radio](docs/advanced.md#radio), use GLO → Advanced → Wi-Fi → Open Radio Login. Enter the displayed address and code on a phone or computer. Keep the browser open while playing a station or local file. The FM-1 mixes the audio with the synth. Use SELECT to highlight a section, OCT+ to open it and OCT- to return. See [available features](docs/advanced.md#sections).

Run `make resume` for the current status, `make check` to verify downloads and guides, and `make quick` for offline tests.

[Build and test](docs/build.md) · [Source layout](docs/build.md#source-layout) · [Changelog](CHANGELOG.md) · [Roadmap](docs/roadmap.md)

## Support and security

[Ask a question](https://github.com/mdmarinato/MDMA/discussions) · [Report a bug](https://github.com/mdmarinato/MDMA/issues/new?template=bug_report.md) · [Contribute](.github/CONTRIBUTING.md) · [Security and privacy](.github/SECURITY.md)

## Attribution and use

Independent firmware by [mdmarinato](https://github.com/mdmarinato), based on [Dinghy](https://github.com/zvenson/dinghy). [GPL-3.0-only](LICENSE) · [Source and third-party notices](docs/licenses.md)
