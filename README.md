# MDMA for M-VAVE FM-1

[![Build and tests](https://github.com/mdmarinato/MDMA/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/mdmarinato/MDMA/actions/workflows/ci.yml)
[![Firmware download](https://github.com/mdmarinato/MDMA/actions/workflows/live.yml/badge.svg?branch=main)](https://github.com/mdmarinato/MDMA/actions/workflows/live.yml)

Play six sound layers on the M-VAVE FM-1. Each city stores its own sounds, settings and four drum scenes. Switch scenes, mute individual drums and shape a 16-step pattern while it plays.

**[Test 0.8.0-rc2](https://github.com/mdmarinato/MDMA/releases/tag/v0.8.0-rc2)** · [RC2 files and emulator](downloads/v0.8.0-rc2/README.md) · [Hardware checklist](docs/candidate.md) · [Screen guide](docs/screens.md) · [City colors](docs/skins.md)

The pre-release combines Classic and Prisma in one firmware package. It adds city colors, grouped settings and consistent layer buttons. Back up your cities before testing. The stable download and online emulator still use 0.7.7.

**[Download 0.7.7](https://github.com/mdmarinato/MDMA/releases/tag/v0.7.7)** · **[Play in FM-1 Emu](https://joakimeriksson.github.io/fm1-emu/?package=https%3A%2F%2Fraw.githubusercontent.com%2Fmdmarinato%2FMDMA%2F4081eb40fcb8e4cac70e40640637e46baa7daed1%2Fdownloads%2Fv0.7.7%2Fmdma-0.7.7.fwsc&name=MDMA%200.7.7&mhz=100)** · [Visual guide](docs/screens.md) · [Controls](docs/controls.md) · [All guides](docs/README.md)

| Arpeggiator | Controls | Drum mutes |
| --- | --- | --- |
| ![Playing a chord](docs/screens/prisma-playing.png) | ![ARP controls](docs/screens/prisma-help.png) | ![Drum sequencer](docs/screens/prisma-drums.png) |

[What changed](downloads/v0.7.7/README.md) · [Install and recover](docs/install.md) · [Earlier 0.5.7](downloads/v0.5.7/README.md) · [Roadmap](docs/roadmap.md)

## First groove

1. Open the emulator link above and press **Start**. Press **HOME** until **LIST** appears.
2. Turn **PRESETS** to choose a city. With all layers off, press **PLAY/STOP** to start DRUMS and BASS. The second black key selects GROOVE.
3. Press **ARP** and hold a chord on the white keys. Release to stop. The last black key toggles direct play. Press **ARP** again to exit.
4. Hold **EDIT** for half a second to see the controls on the current page. Release to return.
5. Tap **EDIT**, release it and press **REC** for MATRIX. Press **REC** again to cycle through the lab pages. **HOME** returns to LIST.

| Modulation | Envelope | Scope |
| --- | --- | --- |
| ![Matrix on bass](docs/screens/prisma-matrix.png) | ![Contour controls](docs/screens/prisma-contour.png) | ![Live trace and spectrum](docs/screens/prisma-scope.png) |

## Play live on 0.8.0-rc2

**One firmware, two skins.** Hold **REC in LIST** for 600 ms or use **GLO → SKIN** to switch between Prisma and Classic while playing. Only the display changes. The sound engine, menus, controls, MIDI mapping and saved cities stay the same. The FM-1 starts in Prisma.

| Prisma | Classic |
| --- | --- |
| ![Prisma drum sequencer](docs/screens/prisma-drums.png) | ![Classic drum sequencer](docs/screens/classic-drums.png) |

**City colors.** Turn PRESETS to change cities. In **GLO → PALETTE**, turn ALGORITHM to override the automatic accent for this city until restart. The three factory cities and all 16 generator recipes have distinct accents.

**Layer controls.** Use OCT− and OCT+ in EDIT, MATRIX, CONTOUR or SEQ. Release held steps first. In the six REC tools, tap REC for the next tool or hold it and turn SELECT to jump directly.

Open **SEQ → DRUMS**. Use black keys 5–10 to mute individual lanes. Hold **LFO** and tap a lane to isolate it. Release LFO and add any other lanes. Black key 11 restores all six.

[Live performance](docs/performance.md) · [Compare skins](docs/skins.md) · [MIDI](docs/performance.md#midi)

## Back up and restore cities

Shape all six layers, edit melodic steps or try **Vary all melodies** without changing the drums. Download [City Designer for 0.7.7](https://github.com/mdmarinato/MDMA/releases/download/v0.7.7/MDMA-City-Designer-0.7.7.html) and open the HTML file in your browser to edit cities offline. Keep your original JSON file. Restoring a set replaces the main save and deletes any cities missing from the new set. The separate POINT save stays intact.

[Backup and restore guide](docs/backup.md) · [Recovery](docs/install.md#recovery)

## Project

[Build and test](docs/build.md) · [Measurements](docs/lab.md#emulator-results) · [Changelog](CHANGELOG.md) · [Contributing](.github/CONTRIBUTING.md) · [Firmware Hub](https://thefirmwarehub.com/firmware/mdma)

[Discussions](https://github.com/mdmarinato/MDMA/discussions) · [Report a bug](https://github.com/mdmarinato/MDMA/issues/new) · [Security and privacy](.github/SECURITY.md)

## Attribution and use

MDMA is an independent community firmware by [mdmarinato](https://github.com/mdmarinato), based on Dinghy and distributed under GPL-3.0-only. [License](LICENSE) · [Dinghy credits and third-party notices](https://github.com/zvenson/dinghy/blob/ea1b6bf5973b11f9b4b806d08155602aaa0b505e/LICENSING.md)
