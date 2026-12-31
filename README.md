# MDMA

**[Download mdma-1.3.0.fwsc](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/mdma-1.3.0.fwsc)** · [Install and recover](docs/install.md) · [SHA-256](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/SHA256SUMS-STOCK.txt) · [Release notes](https://github.com/mdmarinato/MDMA/releases/tag/v1.3.0)

**Stock firmware for the M-VAVE FM-1.** Back up your cities, verify the 612,252-byte file and select it directly in the Firmware Hub. No previous package or conversion is required.

[Corresponding source](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/MDMA-1.3.0-source.zip) · [Notices](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/MDMA-1.3.0-NOTICES.md) · [GPLv3](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/LICENSE.txt) · [Apache 2.0](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/Apache-2.0.txt)

<details>
<summary>Optional offline upgrades from a saved 1.2.9 file</summary>

Use an authorized copy of the [1.2.9 base file](https://github.com/mdmarinato/MDMA/releases/download/v1.2.9/mdma-1.2.9.fwsc) to generate the same image locally. Keep it for rollback.

[HTML updater](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/mdma-1.3.0.html) · [Python updater](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/mdma-1.3.0.py) · [Original checksums](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/SHA256SUMS)

</details>

[![Build and tests](https://github.com/mdmarinato/MDMA/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/mdmarinato/MDMA/actions/workflows/ci.yml)
[![Latest release](https://img.shields.io/github/v/release/mdmarinato/MDMA?label=version)](https://github.com/mdmarinato/MDMA/releases/latest)
[![GPL-3.0-only](https://img.shields.io/badge/license-GPL--3.0--only-blue)](LICENSE)

Performance firmware for the FM-1 with built-in Wi-Fi, Bluetooth audio, live radio, sampling, and FM Reader and Big Screen accessibility.

[Download the 1.3.0 performance cockpit](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/MDMA-Performance-1.3.0.zip) · [Open the extracted tools](docs/install.md#verify-city-designer) · [Product overview](docs/overview.html)

From a local checkout, open [the cockpit](docs/performance-cockpit.html) in a browser. The visual lab is experimental.

The [LittleSeed 0.9.0 release](https://github.com/mdmarinato/littleseed/releases/tag/v0.9.0) contains the stock OTA application. The [connection guide](docs/interoperability.md) describes the separate MIDI experiments. Choose one clock leader and use a USB host or the separate BLE profiles. See [visual capture](docs/visual-mask.md) and the [binary distribution review](firmware/notices/ac79-distribution.md) for the experimental features and their limits.

## Features

- Six instrument layers, synthesized voice, sampler, sequencer and performance tools.
- Wi-Fi audio streaming, Bluetooth audio, USB audio and MIDI connectivity.
- City Designer, synchronized live visuals and project management.
- FM-1 Reader screen-reader support and Big Screen display mirroring.
- Multiple skins, advanced audio routing, effects and visualizers.

## First groove

Back up your cities before updating. Keep the original JSON available for recovery. Start at low volume, press **HOME** for LIST, choose a city with **PRESETS**, then press **PLAY/STOP**. Turn **SELECT** to choose a layer and hold **GLO** for contextual help.

## Guides

| Task | Documentation |
| --- | --- |
| Install, update or recover firmware | [Installation and recovery](docs/install.md) · [Hardware checklist](docs/hardware.md) |
| Learn controls and perform | [Controls](docs/controls.md) · [Live performance](docs/performance.md) |
| Create sounds and projects | [Sampling, Vocal and Scenes](docs/creative-tools.md) · [Skins](docs/skins.md) |
| Connect audio, Bluetooth, Wi-Fi and MIDI | [Advanced connectivity](docs/advanced.md) · [MIDI Monitor](docs/midi-monitor.md) · [MDMA × LittleSeed connection matrix](docs/interoperability.md) |
| Use accessibility features | [FM-1 Reader and Big Screen](docs/accessibility.md) |
| Verify firmware and compatibility | [Qualification report](docs/qualification.md) · [Checksums and archived builds](downloads/README.md) |

## Companion tools

- [Performance cockpit 1.3.0](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/MDMA-Performance-1.3.0.zip) includes City Designer, Live Visual, radio controls and projection.
- Extract the ZIP and open `MDMA-1.3.0/docs/performance-cockpit.html`.
- [Live Visual guide](docs/live.md)
- [Optional wired LittleSeed MIDI host bridge](docs/usb-midi-bridge.md)

## Development

[Build and test](docs/build.md) · [Architecture and roadmap](docs/roadmap.md) · [Changelog](CHANGELOG.md) · [Contributing](.github/CONTRIBUTING.md)

## Support and security

[Discussions](https://github.com/mdmarinato/MDMA/discussions) · [Report a bug](https://github.com/mdmarinato/MDMA/issues/new?template=bug_report.md) · [Security and privacy](.github/SECURITY.md)

## Credits and license

By [mdmarinato](https://github.com/mdmarinato), based on [Dinghy](https://github.com/zvenson/dinghy). Licensed under [GPL-3.0-only](LICENSE). See [project credits](docs/licenses.md) and [third-party notices](firmware/notices/README.md).
