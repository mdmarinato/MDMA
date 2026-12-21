# MDMA 0.9.5 · Creative Tools

[Test firmware](downloads/v0.9.5/README.md) · [Checksum](downloads/v0.9.5/SHA256SUMS) · [Baseline 0.9.2](downloads/v0.9.2/README.md)

Continue on `release/0.9.5`. The 0.9.2 baseline a0210ac contains PRs #29, #32, #33, #34 and #35. Creative Tools builds on it at 36fde47. Keep the published 0.8.5 unchanged until physical review.

- Checkpoint 1 · 17 quick checks passed. Added bounded Prisma drawing, keyboard guards, stale UDP handling, pairing countdown, eight station presets and compact melody rows from the native prototype.
- Checkpoint 2 · Chromium Hub tests passed. PI32v2 build with concurrent Wi-Fi and Classic receiver plus optional BLE MIDI input passed. Four focused suites passed, as did the BLE decoder and GATT simulation. Audio input remains the default.
- Checkpoint 3 · A2DP headphone output linked with an exclusive loan of the receive buffer. Codec, handover, BLE, Reader and Big Screen simulations passed. SELECT changes Bluetooth roles when off. Headphones require Wi-Fi off. Test both startup orders and link quality on hardware.
- Accessibility · [Open FM-1 Reader](https://charlesvestal.github.io/fm1-reader/) · [Português](docs/leitor-pt-BR.md) · [English](docs/accessibility.md). USB MIDI with SysEx, W for a full description, A to repeat.
- Checkpoint 4 · Paused at user request. Native [Mocky-inspired](https://github.com/charlesvestal/fm1-mocky) background upload via paired Wi-Fi Hub, preview and reset. Session RAM only, 60 × 60 RGB332 behind Home, FX and Stage. Build and in-memory HTTP test passed. Remaining pool 1,996 bytes. Browser test, full verification and LCD suite interrupted. Twelve Advanced pages passed on checkpoint 3.
- Next · Fix README, install and download pins for the numbered test image, update docs and rerun make check, make verify, Chromium and LCD. Public stable stays 0.8.5. Confirm on hardware before release.
- Mobile · [Android](https://github.com/pfkellogg/fm1-big-screen-android) and [desktop](https://github.com/pfkellogg/fm1-big-screen) use the existing Big Screen v2 USB protocol. Physical validation pending. [Builds](https://github.com/pfkellogg/fm1-big-screen-builds) are references. [iPhone and iPad](https://github.com/davidpryan/FM1Mirror) require a separate fm1-base pack7 00 59 read-only mirror. Implement 0x50–52 with redaction and timeout, sharing the existing queue. No iOS support yet.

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
