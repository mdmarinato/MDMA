# MDMA changelog

[Install or recover](docs/install.md) · [All releases](https://github.com/mdmarinato/MDMA/releases) · [Roadmap](docs/roadmap.md)

## 0.9.0-rc2 · In testing

- Added the optional [Phrase bank](docs/production.md#try-the-phrase-bank) for 19 sound origins. Choose a one-, two- or four-bar Lead cycle, density, accents and Pluck replies. Existing sets open with phrasing off.
- Added four-bar A/B playback and a Lead and Pluck score to City Designer. Lead MIDI follows ties and rests. Repeated notes close before retriggering.
- Matched backup checks for voice, mixer, FX, origin and tuning data across the browser and firmware. MGR7 stores nonzero phrase controls in a tagged eight-byte extension. Keep RC2 installed while these settings are on flash.
- See the [measured results](docs/qualification.md) and [rollback instructions](docs/production.md#step-memory-and-migration). The stable release remains 0.8.1.

## 0.9.0-rc1 · Earlier test build

- Protected valid saves on failed reads and added fault injection at erase, page and commit boundaries for all five storage kinds.
- Updated the load guard, split SEQ, MAP and city modules and added Studio and Live to both skins.
- Added repeatable per-layer variation choices for new cities, Euclidean drafts, six levels of undo, scene energy, XY motion, adjustable ducking, sample and hold, sound controls and optional lookahead.
- Added opt-in MGR7 projects, a local instrument and backup library, waveform exports, six synchronized stems and MIDI note export. MGR6 remains the default.
- See the [candidate guide](docs/production.md) for rollback limits and [software measurements](docs/qualification.md) for the outstanding device tests.

## [0.8.1](https://github.com/mdmarinato/MDMA/releases/tag/v0.8.1)

- Added a silent, skippable [startup animation](docs/screens.md#startup) and set the [splash image](docs/screens/boot.png) as the Firmware Hub cover. Startup was confirmed on a [physical FM-1](docs/hardware.md).
- Packed the artwork into three-byte runs. Startup reuses the display buffer and leaves the audio engine and city format unchanged.

### Changes carried forward from 0.8.0

- The layer list shows the selected scene. The mixer shows the selected volume once. Hold EDIT for contextual help.
- EDIT → REC opens five performance tools. Hold REC and turn SELECT to jump between them. Diagnostics moved to GLO → SYSTEM.
- Prisma and Classic share the same controls, ARP and MGR6 saves. Both support 19 city colors.
- Rebalanced all six voices and stereo peaks. Earlier load checks and cached effect settings improve [60 MHz headroom](docs/lab.md#emulator-results).

## [0.7.7](https://github.com/mdmarinato/MDMA/releases/tag/v0.7.7)

- Fixed reset failures after editing generated cities. Added validation before writing saves and imports.
- Added modulation, tuning, drum mute groups, undo, Scope and safe boot. City Designer gained six-layer editing and melodic steps.

## [0.6.2 · archived pre-release](https://github.com/mdmarinato/MDMA/tree/v0.6.2/downloads/v0.6.2)

Added programmable drum steps, ARP, scene chains, MIDI learn, snapshots, Prisma and offline city editing. Read the [reset warning](docs/backup.md#reset-warning-for-062) before editing generated cities.

## [0.5.7](https://github.com/mdmarinato/MDMA/releases/tag/v0.5.7)

The [reference firmware](downloads/v0.5.7/README.md) for audio comparisons and POINT migration uses updater ID `FM-1_63620001`.

[Detailed release history and test builds](https://github.com/mdmarinato/MDMA/blob/c77a9341f41396d2c1d78e707a8346601bbbb2a3/CHANGELOG.md) · [Historical benchmarks](https://github.com/mdmarinato/MDMA/blob/c77a9341f41396d2c1d78e707a8346601bbbb2a3/docs/release-0.6.2.md)
