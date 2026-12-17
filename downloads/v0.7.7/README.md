# MDMA 0.7.7 for M-VAVE FM-1

[Play in FM-1 Emu](https://joakimeriksson.github.io/fm1-emu/?package=https%3A%2F%2Fraw.githubusercontent.com%2Fmdmarinato%2FMDMA%2F4081eb40fcb8e4cac70e40640637e46baa7daed1%2Fdownloads%2Fv0.7.7%2Fmdma-0.7.7.fwsc&name=MDMA%200.7.7&mhz=100) · [Screen guide](https://github.com/mdmarinato/MDMA/blob/v0.7.7/docs/screens.md) · [Installation](https://github.com/mdmarinato/MDMA/blob/v0.7.7/docs/install.md)

- **ARP starts ready.** Hold white keys to play. Release to stop. The last black key switches between ARP and direct play. Press ARP again to exit.
- **Hold EDIT for help.** See the controls for the current screen in Prisma or Classic. Release EDIT to return.
- **City Designer covers all six layers.** Edit pitches, rests and ties on four melodic lanes. Shape the Amb drone, drums, mix, effects and EQ. Try Vary all melodies to change the arrangement.
- **Live performance.** Combine drum mutes, scene groups, modulation, envelopes, tuning, undo and a live scope. The 16 shared save records remain compatible with MGR6. The extra 48 records are temporary.
- **Safer city saves.** Factory reset clears edits for removed cities. Records are checked before writing. Previously damaged sectors remain untouched.

## Before installing

Export a [city backup](https://github.com/mdmarinato/MDMA/blob/v0.7.7/docs/backup.md) first. Keep the original JSON. Download the firmware and SHA256SUMS into one folder and run `sha256sum -c SHA256SUMS`. Open the separate City Designer HTML file locally. The updater ID is `FM-1_63770001`.

The host tests and ten emulator workloads passed with zero late blocks in 45,494 measured blocks. The lowest margin was 1.68% at 60 MHz. Use 100 MHz for emulator testing. The reported physical installation was on 0.6.2. Installation, analog output, MIDI ports and recovery on a physical FM-1 remain unverified for 0.7.7.

[Measurements](https://github.com/mdmarinato/MDMA/blob/v0.7.7/docs/lab.md#emulator-results) · [Roadmap](https://github.com/mdmarinato/MDMA/blob/v0.7.7/docs/roadmap.md) · [Previous 0.5.7 release](https://github.com/mdmarinato/MDMA/releases/tag/v0.5.7)

MDMA by [mdmarinato](https://github.com/mdmarinato)
