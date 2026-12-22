# MDMA for M-VAVE FM-1

**[1.0.0 · Latest](https://github.com/mdmarinato/MDMA/releases/tag/v1.0.0)** · [Firmware](https://github.com/mdmarinato/MDMA/releases/download/v1.0.0/mdma-1.0.0.fwsc) · [SHA-256](https://github.com/mdmarinato/MDMA/releases/download/v1.0.0/SHA256SUMS) · [Physical test checklist](https://github.com/mdmarinato/MDMA/releases/download/v1.0.0/CHECKLIST-FM1.md)

**[1.0.0 · release notes](downloads/v1.0.0/README.md)** · Independent Vocal and Sample envelopes and tremolo · [Optional MIDI bridge](docs/rc/deck-link.md) · [Scope and acceptance record](docs/rc/1.0.md) · [Native SAMPLE inputs and DECK](docs/revisao-2/native-input.md)

Build a groove on the FM-1 with six instruments, a synthesized voice and a sampled loop. Back up your cities before updating. Begin with low monitoring levels. [Device checks](docs/hardware.md) remain open.

- **[Bluetooth](docs/advanced.md#connecting-external-audio)** — Choose phone audio input, BLE MIDI input or headphone output. Stop Bluetooth before switching to Wi-Fi.
- **[Wi-Fi and Radio](docs/advanced.md#radio)** — Join a trusted private network, choose OPEN RADIO and enter the displayed address and code in your browser. Play a station or local file and capture a loop into SAMPLE.
- **[FM-1 Reader](https://charlesvestal.github.io/fm1-reader/)** — Connect over USB MIDI for spoken navigation on your computer. Wireless details stay private. [English accessibility guide](docs/accessibility.md) · [Guia em português](docs/leitor-pt-BR.md)

## Start with the eight layers

Turn **SELECT** through SPARKS → VOCAL → SAMPLE → DRUMS in LIST, MAP and MIXER. **HOME** keeps your selection. All eight MIX strips start with **Volume, Pan, Filter, Resonance**. On VOCAL and SAMPLE, press **EDIT** once for SOUND or twice for the editor. **ENV** shapes the amplitude and **LFO** controls tremolo. Each city keeps its settings until power off. PLAY can start the drums with an empty SAMPLE selected. Clips and vocal phrases last for the session only.

[City Designer](https://github.com/mdmarinato/MDMA/releases/download/v1.0.0/MDMA-City-Designer-1.0.0.html) · [Live Visual](https://github.com/mdmarinato/MDMA/releases/download/v1.0.0/MDMA-Live-Visual-1.0.0.html) · [Changes](CHANGELOG.md) · [Panel guide](docs/screens.md)

| LIST · SAMPLE | MAP · VOCAL | MIXER · Eight strips |
| --- | --- | --- |
| ![Empty Sample with the four MIX controls](docs/screens/beta-099-list.png) | ![Vocal selected in the stage map](docs/screens/beta-099-map.png) | ![Eight mixer channels with Vocal selected](docs/screens/beta-099-mixer.png) |

[FM-1 Emu captures from the beta build](https://github.com/mdmarinato/MDMA/actions/runs/50893774750)

[![Build and tests](https://github.com/mdmarinato/MDMA/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/mdmarinato/MDMA/actions/workflows/ci.yml)
[![Latest release](https://img.shields.io/github/v/release/mdmarinato/MDMA?label=version)](https://github.com/mdmarinato/MDMA/releases/latest)
[![Project license, GPL-3.0-only](https://img.shields.io/badge/license-GPL--3.0--only-blue)](LICENSE)
[![Firmware download](https://github.com/mdmarinato/MDMA/actions/workflows/live.yml/badge.svg?branch=main)](https://github.com/mdmarinato/MDMA/actions/workflows/live.yml)

**Em português** · [Guia interativo do painel](docs/ux/Guia-do-painel.html) · [LIST nas três skins](docs/ux/LIST.png) · [Menus](docs/ux/Menus.png) · [Teste de primeiro uso](docs/ux/Exploracao.md) · [Roteiro de revisão](docs/ux/Protocolo-UX.md)

**[Archived test 0.9.6](https://raw.githubusercontent.com/mdmarinato/MDMA/62b3aec1608df891f9dd2e9c142e5fec4f1f2284/downloads/v0.9.6/mdma-0.9.6.fwsc)** · [Test notes](downloads/v0.9.6/README.md) · [Matching City Designer](https://raw.githubusercontent.com/mdmarinato/MDMA/62b3aec1608df891f9dd2e9c142e5fec4f1f2284/docs/backup.html) · [SHA-256](downloads/v0.9.6/SHA256SUMS)

**[Download mdma-0.8.5.fwsc](https://github.com/mdmarinato/MDMA/releases/download/v0.8.5/mdma-0.8.5.fwsc)** · Previous stable 0.8.5 · [SHA-256](https://github.com/mdmarinato/MDMA/releases/download/v0.8.5/SHA256SUMS) · [Verify and install via USB](docs/install.md)

**Before updating**, [back up your cities](docs/backup.md) and keep the original JSON. Saving all cities on 1.0.0 can convert an older set to MGR7. Read the [rollback steps](docs/production.md#step-memory-and-migration) if you plan to return to 0.8.2.

Capture network audio into **Sample** or type a phrase into **Vocal**. Choose **GLO → Skin** to switch skins. Under **GLO → Display**, set the moving logo and choose whether to hear “MDMA. Make music, not projects.” at startup.

[Quick start](#first-groove) · [Guides](docs/README.md) · [Developer setup](docs/build.md#short-edit-cycle) · [Contribute](.github/CONTRIBUTING.md) · [Security](.github/SECURITY.md)

| Fractal | Vocal | Display |
| --- | --- | --- |
| [![Fractal list](docs/screens/v0.9.9/fractal-home.png)](docs/skins.md) | [![Voice editor](docs/screens/v0.9.9/vocal-editor.png)](docs/creative-tools.md#vocal) | [![Screen saver settings](docs/screens/v0.9.9/fractal-display.png)](docs/skins.md#display) |

## First groove

1. Press **HOME** to reach LIST. Turn **PRESETS** to choose a city.
2. With all layers off, press **PLAY/STOP** for drums and bass. Turn the **SELECT** encoder to choose a layer. Play white keys and use black keys **1–4** to change the drum scene.
3. Tap **EDIT** to shape the sound or **FX** for effects and EQ. Hold **FX** and turn **KNOB1** through **KNOB4** for a temporary transition. Release **FX** to bring the mix back. This gesture is called LIVE MASTER FX.
4. Press **HOME** for MAP. Press the separate **SEL** button to switch views. Press **HOME** again for MIXER. Hold **GLO** for help.

## Guides

| Task | Guide |
| --- | --- |
| Update the FM-1 | [Install and recover](docs/install.md) · [Downloads](downloads/README.md) · [Release notes](https://github.com/mdmarinato/MDMA/releases/tag/v1.0.0) |
| Find a control | [Keys and knobs](docs/controls.md) · [Screens](docs/screens.md) · [Prisma, Classic and Fractal](docs/skins.md) |
| Play live | [Performance and MIDI](docs/performance.md) · [Modulation](docs/lab.md) |
| Edit and restore cities | [Backup and restore](docs/backup.md) · [Studio and projects](docs/production.md) |
| Check compatibility | [Physical FM-1 checklist](docs/hardware.md) · [Software results](docs/qualification.md) |

## City Designer

**Previous stable 0.8.5** · [City Designer](https://github.com/mdmarinato/MDMA/releases/download/v0.8.5/MDMA-City-Designer-0.8.5.html) · [Verify the editor](docs/install.md#verify-city-designer)

## Advanced audio and accessibility

[Sample, Vocal and Scenes](docs/creative-tools.md) · [MIDI Monitor](docs/midi-monitor.md) · [AC791N hardware notes](docs/ac791n.md)

Double-tap **GLO** for Advanced or **FX** for TOOLS (Tempo, Sound, Mixer, EQ, FX, Sampler and Meters). Turn **SELECT** to highlight a section, press **OCT+** to open it and **OCT-** to return. Mixer, FX, EQ and Meters follow the selected layer. **ENV** and **ADV** are the short display titles for Envelope and Advanced.

- **[Radio](docs/advanced.md#radio)** — Join a trusted private network in Wi-Fi and choose OPEN RADIO. Enter the displayed address and code on your phone or computer. Play a local file or station and keep the tab visible. Hold PLAY and tap HOME to pause or resume Radio independently. Press ENV on Radio to end the session.
- **[Bluetooth and USB audio](docs/advanced.md#connecting-external-audio)** — Turn Wi-Fi off before pairing. For USB, start with host monitoring off. Choose the recording source with knob 2.
- **[Reader and Big Screen](docs/accessibility.md)** — Use USB MIDI for spoken controls or a magnified display on your computer.

Before performing, try the [device checklist](docs/hardware.md) with a copy of your set. See [test results and limitations](docs/qualification.md) for the exact package.

## Development

Start from [the current main branch](.github/CONTRIBUTING.md#start-a-development-branch). Run `make resume` for status, `make check` for links and checksums, and `make quick` for local regression tests.

[Build and test](docs/build.md) · [Source layout](docs/build.md#source-layout) · [Changelog](CHANGELOG.md) · [Roadmap](docs/roadmap.md) · [Previous versions](downloads/README.md)

## Support and security

[Ask a question](https://github.com/mdmarinato/MDMA/discussions) · [Report a bug](https://github.com/mdmarinato/MDMA/issues/new?template=bug_report.md) · [Contribute](.github/CONTRIBUTING.md) · [Security and privacy](.github/SECURITY.md)

## Attribution and use

- **Instrument and editor** — [mdmarinato](https://github.com/mdmarinato), built on [Dinghy](https://github.com/zvenson/dinghy). The updated display initialization follows Dinghy 0.6.1 and Jake Handy’s work on the panel sequence.
- **Audio and connectivity** — [maxravedj’s Audio Router](https://github.com/maxravedj/fm1-audio-router), Charles Vestal’s fm1-base and [FM-1 Radio](https://github.com/charlesvestal/fm1-radio), Henri David’s Optimist radio stacks and the lwIP contributors. See [component revisions and licenses](firmware/notices/README.md) for the SBC decoder, platform and loader credits.
- **Accessibility and testing** — Charles Vestal’s [FM-1 Reader](https://github.com/charlesvestal/fm1-reader), [Big Screen](https://github.com/pfkellogg/fm1-big-screen) by pfkellogg and [FM-1 Emu](https://github.com/joakimeriksson/fm1-emu) by Joakim Eriksson. These are separate companion projects.

Independent firmware and City Designer by [mdmarinato](https://github.com/mdmarinato), based on [Dinghy](https://github.com/zvenson/dinghy). [GPL-3.0-only](LICENSE) · [Project credits](docs/licenses.md) · [Third-party notices](firmware/notices/README.md)
