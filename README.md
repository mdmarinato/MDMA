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

## Testing 0.9.6

The [0.9.6 test firmware](https://github.com/mdmarinato/MDMA/pull/36) adds Vocal, Sample, Radio, Bluetooth and USB accessibility. Connect [FM-1 Reader](https://charlesvestal.github.io/fm1-reader/) over USB MIDI for spoken controls. [Guia em português](https://github.com/mdmarinato/MDMA/blob/release/0.9.5/docs/leitor-pt-BR.md) · [Credits](https://github.com/mdmarinato/MDMA/blob/release/0.9.5/docs/licenses.md)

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

## City Designer

[City Designer](https://github.com/mdmarinato/MDMA/releases/download/v0.8.5/MDMA-City-Designer-0.8.5.html) · [Verify the editor](docs/install.md#verify-city-designer)

## Development

[Start a development branch](.github/CONTRIBUTING.md#start-a-development-branch). Run `make resume` for the current status, `make check` to verify downloads and guides, and `make quick` for offline tests.

[Build and test](docs/build.md) · [Source layout](docs/build.md#source-layout) · [Changelog](CHANGELOG.md) · [Roadmap](docs/roadmap.md)

## Support and security

[Ask a question](https://github.com/mdmarinato/MDMA/discussions) · [Report a bug](https://github.com/mdmarinato/MDMA/issues/new?template=bug_report.md) · [Contribute](.github/CONTRIBUTING.md) · [Security and privacy](.github/SECURITY.md)

## Attribution and use

Independent firmware by [mdmarinato](https://github.com/mdmarinato), based on [Dinghy](https://github.com/zvenson/dinghy). [GPL-3.0-only](LICENSE) · [Source and third-party notices](docs/licenses.md)
