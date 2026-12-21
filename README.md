# MDMA for M-VAVE FM-1

**[0.9.9 Beta · Latest](https://github.com/mdmarinato/MDMA/releases/tag/v0.9.9)** · [Firmware](https://github.com/mdmarinato/MDMA/releases/download/v0.9.9/mdma-0.9.9.fwsc) · [SHA-256](https://github.com/mdmarinato/MDMA/releases/download/v0.9.9/SHA256SUMS) · [Physical test checklist](https://github.com/mdmarinato/MDMA/releases/download/v0.9.9/CHECKLIST-FM1.md)

Build a groove on the FM-1 with six instruments, a synthesized voice and a sampled loop. Back up your cities before installing the beta. Physical validation is still in progress.

- **[Bluetooth](https://github.com/mdmarinato/MDMA/blob/v0.9.9/docs/advanced.md#connecting-external-audio)** — Choose phone audio input, BLE MIDI input or headphone output. Stop Bluetooth before switching to Wi-Fi.
- **[Wi-Fi and Radio](https://github.com/mdmarinato/MDMA/blob/v0.9.9/docs/advanced.md#radio)** — Join a trusted private network, choose OPEN RADIO and enter the displayed address and code in your browser. Play a station or local file and capture a loop into SAMPLE.
- **[FM-1 Reader](https://charlesvestal.github.io/fm1-reader/)** — Connect over USB MIDI for spoken navigation on your computer. Wireless details stay private. [English accessibility guide](https://github.com/mdmarinato/MDMA/blob/v0.9.9/docs/accessibility.md) · [Guia em português](https://github.com/mdmarinato/MDMA/blob/v0.9.9/docs/leitor-pt-BR.md)

## New in the beta

Turn **SELECT** through SPARKS → VOCAL → SAMPLE → DRUMS in LIST, MAP and MIXER. **HOME** keeps your selection. All eight MIX strips start with **Volume, Pan, Filter, Resonance**. On VOCAL and SAMPLE, tap **ENV** to switch between MIX and SOUND. Clips and vocal phrases last for the session only.

[City Designer](https://github.com/mdmarinato/MDMA/releases/download/v0.9.9/MDMA-City-Designer-0.9.9.html) · [Live Visual](https://github.com/mdmarinato/MDMA/releases/download/v0.9.9/MDMA-Live-Visual-0.9.9.html) · [Changes](https://github.com/mdmarinato/MDMA/blob/v0.9.9/CHANGELOG.md) · [Panel guide](https://github.com/mdmarinato/MDMA/blob/v0.9.9/docs/screens.md)

| LIST · SAMPLE | MAP · VOCAL | MIXER · Eight strips |
| --- | --- | --- |
| ![Empty Sample with the four MIX controls](docs/screens/beta-099-list.png) | ![Vocal selected in the stage map](docs/screens/beta-099-map.png) | ![Eight mixer channels with Vocal selected](docs/screens/beta-099-mixer.png) |

[FM-1 Emu captures from the beta build](https://github.com/mdmarinato/MDMA/actions/runs/50893774750)

## Previous stable 0.8.5

[![Build and tests](https://github.com/mdmarinato/MDMA/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/mdmarinato/MDMA/actions/workflows/ci.yml)
[![Latest release](https://img.shields.io/github/v/release/mdmarinato/MDMA?label=version)](https://github.com/mdmarinato/MDMA/releases/latest)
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
| Update the FM-1 | [Install and recover](docs/install.md) · [Downloads](downloads/README.md) · [Release notes](https://github.com/mdmarinato/MDMA/releases/tag/v0.9.9) |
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

- **Instrument and editor** — [mdmarinato](https://github.com/mdmarinato), built on [Dinghy](https://github.com/zvenson/dinghy). The updated display initialization follows Dinghy 0.6.1 and Jake Handy’s work on the panel sequence.
- **Audio and connectivity** — [maxravedj’s Audio Router](https://github.com/maxravedj/fm1-audio-router), Charles Vestal’s fm1-base and [FM-1 Radio](https://github.com/charlesvestal/fm1-radio), Henri David’s Optimist radio stacks and the lwIP contributors. See [component revisions and licenses](https://github.com/mdmarinato/MDMA/blob/v0.9.9/firmware/notices/README.md) for the SBC decoder, platform and loader credits.
- **Accessibility and testing** — Charles Vestal’s [FM-1 Reader](https://github.com/charlesvestal/fm1-reader), [Big Screen](https://github.com/pfkellogg/fm1-big-screen) by pfkellogg and [FM-1 Emu](https://github.com/joakimeriksson/fm1-emu) by Joakim Eriksson. These are separate companion projects.

[Full beta credits and licenses](https://github.com/mdmarinato/MDMA/blob/v0.9.9/docs/licenses.md)

Independent firmware by [mdmarinato](https://github.com/mdmarinato), based on [Dinghy](https://github.com/zvenson/dinghy). [GPL-3.0-only](LICENSE) · [Source and third-party notices](docs/licenses.md)
