# MDMA for M-VAVE FM-1

**USB MIDI accessibility** · [Open FM-1 Reader](https://charlesvestal.github.io/fm1-reader/) · [Tutorial em português](docs/leitor-pt-BR.md) · [English guide](docs/accessibility.md)

[![Build and tests](https://github.com/mdmarinato/MDMA/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/mdmarinato/MDMA/actions/workflows/ci.yml)
[![Latest stable release](https://img.shields.io/github/v/release/mdmarinato/MDMA?label=version)](https://github.com/mdmarinato/MDMA/releases/latest)
[![Project license, GPL-3.0-only](https://img.shields.io/badge/license-GPL--3.0--only-blue)](LICENSE)
[![Firmware download](https://github.com/mdmarinato/MDMA/actions/workflows/live.yml/badge.svg?branch=main)](https://github.com/mdmarinato/MDMA/actions/workflows/live.yml)

**[Download mdma-0.9.2.fwsc](https://github.com/mdmarinato/MDMA/releases/download/v0.9.2/mdma-0.9.2.fwsc)** · Stable 0.9.2 · [SHA-256](https://github.com/mdmarinato/MDMA/releases/download/v0.9.2/SHA256SUMS) · [Verify and install via USB](docs/install.md)

**Before updating**, [back up your cities](docs/backup.md) and keep the original JSON. Saving all cities on 0.9.2 can convert an older set to MGR7. Read the [rollback steps](docs/production.md#step-memory-and-migration) if you plan to return to 0.8.2.

Play six layers, switch drum scenes and shape sounds live on the M-VAVE FM-1. Prisma and Classic share the same controls, audio engine and save format.

[Quick start](#first-groove) · [Guides](docs/README.md) · [Developer setup](docs/build.md#short-edit-cycle) · [Contribute](.github/CONTRIBUTING.md) · [Security](.github/SECURITY.md)

| Layer list | Envelope | Advanced |
| --- | --- | --- |
| [![Prisma layer list](docs/screens/v0.9.2/prisma-list.png)](docs/controls.md) | [![Prisma envelope](docs/screens/v0.9.2/prisma-env.png)](docs/lab.md) | [![Advanced connections](docs/screens/v0.9.2/prisma-adv.png)](docs/advanced.md) |

## First groove

1. Press **HOME** to reach LIST. Turn **PRESETS** to choose a city.
2. With all layers off, press **PLAY/STOP** for drums and bass. Turn the **SELECT** encoder to choose a layer. Play white keys and use black keys **1–4** to change the drum scene.
3. Tap **EDIT** to shape the sound or **FX** for effects and EQ. Hold **EDIT** and turn **KNOB1** through **KNOB4** for a temporary transition. Release **EDIT** to bring the mix back.
4. Press **HOME** for MAP. Press the separate **SEL** button to switch views. Press **HOME** again for MIXER. Hold **GLO** for help.

## Guides

| Task | Guide |
| --- | --- |
| Update the FM-1 | [Install and recover](docs/install.md) · [Downloads](downloads/README.md) · [Release notes](downloads/v0.9.2/README.md) |
| Find a control | [Keys and knobs](docs/controls.md) · [Screens](docs/screens.md) · [Prisma and Classic](docs/skins.md) |
| Play live | [Performance and MIDI](docs/performance.md) · [Modulation](docs/lab.md) |
| Edit and restore cities | [Backup and restore](docs/backup.md) · [Studio and projects](docs/production.md) |
| Check compatibility | [Physical FM-1 checklist](docs/hardware.md) · [Software results](docs/qualification.md) |

## Optional tools

[City Designer](https://github.com/mdmarinato/MDMA/releases/download/v0.9.2/MDMA-City-Designer-0.9.2.html) · [Verify the editor](docs/install.md#verify-city-designer) · [Play in FM-1 Emu](https://joakimeriksson.github.io/fm1-emu/?package=https%3A%2F%2Fraw.githubusercontent.com%2Fmdmarinato%2FMDMA%2F3ef3a5986ed01287b6d8d92de6320426509e05bd%2Fdownloads%2Fv0.9.2%2Fmdma-0.9.2.fwsc&name=MDMA%200.9.2&mhz=100)

## Advanced audio and accessibility

Double-tap **GLO** for Advanced. Turn **SELECT** to highlight a section, press **OCT+** to open it and **OCT-** to return. Mixer, FX, EQ and Meters follow the selected layer. **ENV** and **ADV** are the short display titles for Envelope and Advanced.

- **[Radio](docs/advanced.md#radio)** — Join a trusted private network in Wi-Fi and choose OPEN RADIO LOGIN. Enter the displayed address and code on your phone or computer. Play a local file or station and keep the tab visible. Press ENV on Radio to end the session.
- **[Bluetooth and USB audio](docs/advanced.md#connecting-external-audio)** — Turn Wi-Fi off before pairing. For USB, start with host monitoring off. Choose the recording source with knob 2.
- **[Reader and Big Screen](docs/accessibility.md)** — Use USB MIDI for spoken controls or a magnified display on your computer.

Before performing, try the [device checklist](docs/hardware.md) with a copy of your set. See [test results and limitations](docs/qualification.md) for the exact package.

## Development

Start from [the current main branch](.github/CONTRIBUTING.md#start-a-development-branch). Run `make resume` for status, `make check` for links and checksums, and `make quick` for local regression tests.

[Build and test](docs/build.md) · [Source layout](docs/build.md#source-layout) · [Changelog](CHANGELOG.md) · [Roadmap](docs/roadmap.md) · [Previous versions](downloads/README.md)

## Support and security

[Ask a question](https://github.com/mdmarinato/MDMA/discussions) · [Report a bug](https://github.com/mdmarinato/MDMA/issues/new?template=bug_report.md) · [Contribute](.github/CONTRIBUTING.md) · [Security and privacy](.github/SECURITY.md)

## Attribution and use

Independent firmware and City Designer by [mdmarinato](https://github.com/mdmarinato), based on [Dinghy](https://github.com/zvenson/dinghy). [GPL-3.0-only](LICENSE) · [Project credits](docs/licenses.md) · [Third-party notices](firmware/notices/README.md)
