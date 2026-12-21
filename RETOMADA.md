# MDMA 0.9.2 handoff

[Release and credits](downloads/v0.9.2/README.md) · [Software checks](docs/qualification.md) · [Device checklist](docs/hardware.md)

## Start a change

Follow the [branch workflow](.github/CONTRIBUTING.md) to start from the latest main. Run `make resume`, then `make quick` for a short development cycle. Keep published downloads and their checksums intact. See the [build guide](docs/build.md) for independent rebuilds and emulator checks.

## Next device checks

- Back up your cities. Use a spare project and start with MASTER low.
- Verify ENV, ADV, BT and USB in both skins, then check Reader and Big Screen over USB MIDI.
- Play a local WAV and live stations, switch cities with a groove running and check reconnection with Bluetooth separately.
- Check USB recording, saving and recovery. Include the digest, hardware revision and steps in reports. Remove network details and pairing codes.
