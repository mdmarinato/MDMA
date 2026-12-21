# MDMA 0.9.5 · Creative Tools

[Download RC1](downloads/v0.9.5-rc1/README.md) · [Firmware checksum](downloads/v0.9.5-rc1/SHA256SUMS) · [0.9.2 baseline](https://github.com/mdmarinato/MDMA/pull/35)

Continue on `dev/0.9.5`, based on `a0210ac`. Keep the 0.9.2 PR separate. Run `make resume`, `make quick` and `make verify`. The preview manifest selects 0.9.5-rc1. Do not overwrite the numbered firmware.

## Scope and remaining checks

| Item | RC1 progress | Next check |
| --- | --- | --- |
| Radio sampler | 4096 mono frames in RAM at 11025 Hz, automatic loop | Test capture and replacement with a live station |
| Granular | Two overlapping grains, position, size and mix | Listen for gaps during parameter sweeps |
| Audio processing | Tone filter, dry and wet blend, loop crossfade | Measure worst-case audio deadlines with USB capture |
| Generative scenes | Walk and Random, adjustable bars, chance, range and seed | Check manual changes and city transitions |
| Sync | Bar-boundary changes follow internal, USB or TRS MIDI clock | Test transport restart and jitter. Ableton Link remains open |
| Skins | Native Creative Tools in Prisma and Classic with help | Check both physical displays and Reader |
| MDMA Hub | Session code, local station player, one-time backup approval | Test expiry and refusal on a shared LAN |
| Wi-Fi transfers | Export live cities to City Designer JSON | Imports, general files and OTA remain open |
| Favorites | Up to 16 entries in browser storage | Device-side favorites remain open |
| Automatic reconnect | Three bounded stream retries in browser | Wi-Fi loss and login renewal need hardware testing |
| Independent stations | [Porting study](docs/stations.md) | DNS, trusted TLS, MP3 and shared buffer management pending |
| Bluetooth OUT | [SBC source path](docs/bluetooth-out.md) tested separately | Pairing, source transport and memory sharing still required. Firmware retains receiver |
| Stability | All twelve Advanced pages returned with five save pairs unchanged in the emulator | Repeat on a spare FM-1 with simultaneous DSP, synth and USB |
| Documentation | [Preview guide](docs/creative-tools.md) and implementation notes | Finalize after hardware checks |

## Baseline notes

[Release and credits](downloads/v0.9.2/README.md) · [Software checks](docs/qualification.md) · [Device checklist](docs/hardware.md)

## Start a change

Follow the [branch workflow](.github/CONTRIBUTING.md) to start from the latest main. Run `make resume`, then `make quick` for a short development cycle. Keep published downloads and their checksums intact. See the [build guide](docs/build.md) for independent rebuilds and emulator checks.

## Next device checks

- Back up your cities. Use a spare project and start with MASTER low.
- Verify ENV, ADV, BT and USB in both skins, then check Reader and Big Screen over USB MIDI.
- Play a local WAV and live stations, switch cities with a groove running and check reconnection with Bluetooth separately.
- Check USB recording, saving and recovery. Include the digest, hardware revision and steps in reports. Remove network details and pairing codes.
