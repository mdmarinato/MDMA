# MDMA changelog

[Install or recover](docs/install.md) · [All releases](https://github.com/mdmarinato/MDMA/releases) · [Roadmap](docs/roadmap.md)

## In development · 0.8.5-rc4

[FM-1 test package](downloads/v0.8.5-rc4/README.md) · [Controls](docs/controls.md)

- Select scenes manually with the four leftmost black keys, including in ARP. Removed Scene Chain and its status indicators.
- Tap EDIT in MIXER to shape the selected instrument with the meters visible. Tap again to return to the previous mix bank. Hold EDIT for temporary changes across the mix.
- Capture white-key presses from LIST into a 16-step variation. Keep or discard before changing pages. A kept take uses one undo entry.
- Try a new drum rhythm in SEQ with a persistent prompt. Preview, apply or cancel without writing step settings into the previous pattern.
- Tap LFO or ENV for modulation. Find mixer snapshots and diagnostics in MIXER, MIDI Learn in GLO, fine tuning in SCL and mute groups in drum SEQ.
- Reduced LIST to one scene selector. Prisma uses visual knob bars while Classic also displays numeric values.

## Previous test · 0.8.5-rc3

- Hold EDIT and turn the four knobs to shape Tone, Echo, Space and Drive. Release EDIT to return to your mix. Both skins show the current gesture.
- Hold SEQ and tap OCT− or OCT+ to copy or paste a drum or melodic pattern. Undo and redo a paste as one action. If the pattern exceeds the record or byte limit, the destination stays intact.
- Start new sets in MGR7. Older MGR6 saves open in RAM with autosave paused until you confirm a full save. SYSTEM shows remaining step records.
- In City Designer, compare a temporary paste with the current bar, rotate patterns and undo changes. Back up the last verified save over USB independently of unsaved edits.

## Unreleased · 0.8.5-rc2

### RC2

- Open GLO → SYSTEM to measure audio headroom, late blocks and active processing quality. Press SEL to start a fresh measurement. Turn SELECT for device details and the lifetime late count.
- Separate CITIES and PROJECT on the main SYSTEM page. Keep the format identifier under details. Clarify ARP, fill, MIDI controller and save prompts.
- Prevent an in-flight autosave from approving a later project conversion. Protect the affected flash pair after a failed readback. Keep a manual save request out of a busy write.
- Reduce work in the final audio protection tier, skip silent ambience voices and preserve roll timing. Test normal and guarded playback against RC1 across all 19 city banks.
- Add `make report` to check the benchmark identity before printing its timing table.

### RC1

- Hold REC on MAP to edit motion. Tap REC for Scope. Levels now follows the audible bar and separates layer peaks from master limiting.
- Keep pending project changes protected across single-city saves after a reset. The SAVE screen explains when Save All is required.
- Added City 4, 8 and 16 cycles to Studio and City Designer with separate Bass and Lead choices, scene endings and six-layer accents.
- Added PHR3 only for projects using City cycles. Existing cycle values and MGR6 retain their formats. [Rollback instructions](docs/production.md#city-cycles)
- Fixed backup selection when the newer record has a valid checksum but contains an invalid city. Restoring the older copy keeps writes blocked.
- Restored full drum rate after sustained spare capacity. Added a lighter emergency filter, adjusted the instrument envelopes and colour controls, and faded tempo and room changes.
- Extended browser diagnostics, audio measurements and the timing matrix. [Test package](downloads/v0.8.5-rc2/README.md)

## [0.8.2](https://github.com/mdmarinato/MDMA/releases/tag/v0.8.2)

- Added a single **NEXT** destination on every screen while a city change waits for the next bar. Immediate selections cancel the queue. A city change closes an outdated save or reset review.
- Standardized titles on Prisma and Classic, removed the decorative line and expanded the names of controls. GLOBAL scrolls through eleven settings with SELECT. The footer stays outside the list.
- Replaced HIT SHAPE with the four actual step parameters. Hold a white key to edit. ENVELOPE cycles through dynamics, rules and step effects.
- Updated drum mutes, arpeggiator controls, fills and static MAP. Added Studio, level meters, performance tools and [Phrase and Bass controls](docs/production.md).
- Separated MAIN SAVE and CITY BACKUP. Protected the last good save against failed reads and expanded interruption tests. Optional MGR7 stores 64 shared edit records. [Compatibility and rollback](docs/production.md#step-memory-and-migration)
- Added offline scene comparisons, waveform and MIDI exports, six stems and a local instrument library to City Designer. [Measurements and test limits](docs/qualification.md)

## 0.8.1

- Added a silent, skippable [startup animation](docs/screens.md#startup) and set the [splash image](docs/screens/boot.png) as the Firmware Hub cover. Startup was confirmed on a [physical FM-1](docs/hardware.md).
- Packed the artwork into three-byte runs. Startup reuses the display buffer and leaves the audio engine and city format unchanged.

### Changes carried forward from 0.8.0

- The layer list shows the selected scene. The mixer shows the selected volume once. Hold EDIT for contextual help.
- EDIT → REC opens five performance tools. Hold REC and turn SELECT to jump between them. Diagnostics moved to GLO → SYSTEM.
- Prisma and Classic share the same controls, ARP and MGR6 saves. Both support 19 city colors.
- Rebalanced all six voices and stereo peaks. Earlier load checks and cached effect settings improve [60 MHz headroom](docs/lab.md#emulator-results).

## 0.7.7

- Fixed reset failures after editing generated cities. Added validation before writing saves and imports.
- Added modulation, tuning, drum mute groups, undo, Scope and safe boot. City Designer gained six-layer editing and melodic steps.

## [0.6.2 · archived pre-release](https://github.com/mdmarinato/MDMA/tree/v0.6.2/downloads/v0.6.2)

Added programmable drum steps, ARP, scene chains, MIDI learn, snapshots, Prisma and offline city editing. Read the [reset warning](docs/backup.md#reset-warning-for-062) before editing generated cities.

## [0.5.7](https://github.com/mdmarinato/MDMA/releases/tag/v0.5.7)

The [reference firmware](downloads/v0.5.7/README.md) for audio comparisons and POINT migration uses updater ID `FM-1_63620001`.

[Detailed release history and test builds](https://github.com/mdmarinato/MDMA/blob/c77a9341f41396d2c1d78e707a8346601bbbb2a3/CHANGELOG.md) · [Historical benchmarks](https://github.com/mdmarinato/MDMA/blob/c77a9341f41396d2c1d78e707a8346601bbbb2a3/docs/release-0.6.2.md)
