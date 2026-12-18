# MDMA for M-VAVE FM-1

Play six layers, switch between four scenes and edit patterns while the sequencer runs. Each city stores its own sounds, mix and patterns.

**[Play 0.8.2 in FM-1 Emu](https://joakimeriksson.github.io/fm1-emu/?package=https%3A%2F%2Fraw.githubusercontent.com%2Fmdmarinato%2FMDMA%2F2056d00e98a7f5485ba7462d2ac7e9d34f92df13%2Fdownloads%2Fv0.8.2%2Fmdma-0.8.2.fwsc&name=MDMA%200.8.2&mhz=100)** · **[Download 0.8.2](https://github.com/mdmarinato/MDMA/releases/download/v0.8.2/mdma-0.8.2.fwsc)** · [Verify the download](docs/install.md#verify-the-download) · [Release notes](https://github.com/mdmarinato/MDMA/releases/tag/v0.8.2)

| Layer list | Stage map | Mixer |
| --- | --- | --- |
| ![List with Bass selected](docs/screens/prisma-home.png) | ![MAP showing pan and filter positions for six layers](docs/screens/prisma-map.png) | ![Mixer with six level meters](docs/screens/prisma-levels.png) |

**New in 0.8.2** · [Performance controls](docs/production.md#performance-controls) · [Studio and projects](docs/production.md) · [Software checks](docs/qualification.md)

During playback, **NEXT > city** shows which city will start at the next bar. Turn SELECT in GLOBAL to scroll through settings. Hold EDIT to see the controls on the current page. Both skins use the same layout.

**Back up your cities before updating.** The default save format stays MGR6. [Project mode](docs/production.md#step-memory-and-migration) saves more steps and sound settings. Older releases cannot read MGR7.

## Device test branch

**[Test 0.8.5-rc2](downloads/v0.8.5-rc2/README.md)** · [Firmware](https://raw.githubusercontent.com/mdmarinato/MDMA/6f924e315a16a6f9243b2e3ace0884624400a69c/downloads/v0.8.5-rc2/mdma-0.8.5-rc2.fwsc) · [Checksum](downloads/v0.8.5-rc2/SHA256SUMS) · [Device checklist](docs/hardware.md#085-rc2-trial)

Open **GLO → SYSTEM → OCT+** to see the new [audio test and save modes](downloads/v0.8.5-rc2/README.md#audio-test). RC2 reduces peak processing time on dense six-layer mixes and protects project changes during an autosave. Both skins use the same controls.

**0.8.2 remains the public release.** Back up your set and start in MGR6. Read [compatibility and rollback](docs/production.md#city-cycles) before saving a project.

## First groove

1. In the emulator, press **Start**. On the FM-1, press **HOME** until the six layers appear. Turn **PRESETS** to choose a city.
2. With all layers off, press **PLAY/STOP** to start drums and bass. Black keys **1–4** select Intro, Groove, Tension and Peak.
3. Press **HOME** for **MAP**. Turn **SELECT** to follow a layer. Press **HOME** again for **MIXER**, then once more to return to **LIST**.
4. Hold **EDIT** for help. Release it to return to the same screen.

## Development

Run `make resume` for the current checkpoint and `make quick` for offline tests. See [the build guide](docs/build.md#short-edit-cycle) for focused checks, logs and full verification. After the emulator suite, run `make report` to print the timing table for the verified binary.

## Guides

| Task | Links |
| --- | --- |
| Update the FM-1 | [Back up cities first](docs/backup.md) · [Install over USB](docs/install.md#install-over-usb) · [Recovery](docs/install.md#recovery) |
| Find a control | [Screen guide](docs/screens.md) · [Keys and knobs](docs/controls.md) · [Skins](docs/skins.md) |
| Play live | [Drum mutes](docs/performance.md#choose-any-combination-of-drums) · [ARP](docs/screens.md#arpeggiator) · [MIDI](docs/performance.md#midi) |
| Design a sound | [City Designer](https://github.com/mdmarinato/MDMA/releases/download/v0.8.2/MDMA-City-Designer-0.8.2.html) · [Melodies](docs/performance.md#edit-a-melody) · [Modulation](docs/lab.md#modulation-and-tuning) |

[All guides](docs/README.md) · [Releases](downloads/README.md) · [Changelog](CHANGELOG.md) · [Roadmap](docs/roadmap.md) · [Build and test](docs/build.md)

## Attribution and use

Independent firmware by [mdmarinato](https://github.com/mdmarinato), based on [Dinghy](https://github.com/zvenson/dinghy). [GPL-3.0-only](LICENSE) · [Third-party notices](https://github.com/zvenson/dinghy/blob/ea1b6bf5973b11f9b4b806d08155602aaa0b505e/LICENSING.md)
