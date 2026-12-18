# MDMA for M-VAVE FM-1

Play six layers, switch between four scenes and edit patterns while the sequencer runs. Each city stores its own sounds, mix and patterns.

## In development · 0.8.5-rc4

**[Download the FM-1 firmware](https://raw.githubusercontent.com/mdmarinato/MDMA/ecc134736c9ea4f50bdc65795b9457ad63b715bd/downloads/v0.8.5-rc4/mdma-0.8.5-rc4.fwsc)** · [SHA-256](https://raw.githubusercontent.com/mdmarinato/MDMA/ecc134736c9ea4f50bdc65795b9457ad63b715bd/downloads/v0.8.5-rc4/SHA256SUMS) · [Install and roll back](downloads/v0.8.5-rc4/README.md) · [City Designer HTML](https://raw.githubusercontent.com/mdmarinato/MDMA/ecc134736c9ea4f50bdc65795b9457ad63b715bd/docs/backup.html)

One firmware file includes the instruments, sequencer, mixer, Prisma and Classic. [Back up your cities](docs/backup.md) before installing. Older MGR6 sets open with automatic writes paused. **MAIN SAVE → ALL CITIES** converts them to MGR7. Keep your original JSON.

![LIST, live tone controls in MIXER, ARP and drum SEQ in Prisma and Classic](docs/screens/rc4-live.png)

- **Play.** Choose a scene by hand with the first four black keys. It stays selected, including in ARP.
- **Shape the sound.** In MIXER tap EDIT for the selected instrument. Tap again to mix. Hold EDIT and turn the knobs for temporary Tone, Echo, Space and Drive.
- **Record.** Tap REC in LIST while playing. Add notes or drums. SEL keeps the take and REC cancels it.

**[Controls and shortcuts](docs/controls.md)** · [Software checks](docs/qualification.md) · [FM-1 test checklist](docs/hardware.md#085-rc4-trial)

## First groove

1. In the emulator, press **Start**. On the FM-1, press **HOME** until the six layers appear. Turn **PRESETS** to choose a city.
2. With all layers off, press **PLAY/STOP** to start drums and bass. Black keys **1–4** select Intro, Groove, Tension and Peak.
3. Press **HOME** for **MAP**. Turn **SELECT** to follow a layer. Press **HOME** again for **MIXER**, then once more to return to **LIST**.
4. Hold **EDIT** for help. Release it to return to the same screen.

## Published release

**[Play 0.8.2 in FM-1 Emu](https://joakimeriksson.github.io/fm1-emu/?package=https%3A%2F%2Fraw.githubusercontent.com%2Fmdmarinato%2FMDMA%2F2056d00e98a7f5485ba7462d2ac7e9d34f92df13%2Fdownloads%2Fv0.8.2%2Fmdma-0.8.2.fwsc&name=MDMA%200.8.2&mhz=100)** · **[Download 0.8.2](https://github.com/mdmarinato/MDMA/releases/download/v0.8.2/mdma-0.8.2.fwsc)** · [Verify the download](docs/install.md#verify-the-download) · [Release notes](https://github.com/mdmarinato/MDMA/releases/tag/v0.8.2)

[Previous packages](downloads/README.md) · [Published controls](https://github.com/mdmarinato/MDMA/blob/v0.8.2/docs/controls.md)

## Development

Run `make resume` for the current checkpoint and `make quick` for offline tests. See [the build guide](docs/build.md#short-edit-cycle) for focused checks, logs and full verification. After the emulator suite, run `make report` to print the timing table for the verified binary.

## Guides

| Task | Links |
| --- | --- |
| Update the FM-1 | [Back up cities first](docs/backup.md) · [Install over USB](docs/install.md#install-over-usb) · [Recovery](docs/install.md#recovery) |
| Find a control | [Screen guide](docs/screens.md) · [Keys and knobs](docs/controls.md) · [Skins](docs/skins.md) |
| Play live | [Drum mutes](docs/performance.md#choose-any-combination-of-drums) · [ARP](docs/performance.md#arp-and-performance-controls) · [MIDI](docs/performance.md#midi) |
| Design a sound | [City Designer](docs/backup.md) · [Melodies](docs/performance.md#edit-a-melody) · [Modulation](docs/lab.md#modulation-and-tuning) |

[All guides](docs/README.md) · [Releases](downloads/README.md) · [Changelog](CHANGELOG.md) · [Roadmap](docs/roadmap.md) · [Build and test](docs/build.md)

## Attribution and use

Independent firmware by [mdmarinato](https://github.com/mdmarinato), based on [Dinghy](https://github.com/zvenson/dinghy). [GPL-3.0-only](LICENSE) · [Third-party notices](https://github.com/zvenson/dinghy/blob/ea1b6bf5973b11f9b4b806d08155602aaa0b505e/LICENSING.md)
