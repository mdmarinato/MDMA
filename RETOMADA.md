# MDMA 0.8.6-rc10 test handoff

[RC10 package and test order](downloads/v0.8.6-rc10/README.md) · [Software checks](docs/qualification.md) · [Previous RC9](downloads/v0.8.6-rc9/README.md)

The owner reported good operation on RC9 apart from crowded audio titles and asked about pairing. RC10 keeps the existing Bluetooth states and uses BT and USB in the large headers. Check the title spacing, Reader over USB MIDI and Bluetooth on the physical unit.

## Before promoting 0.8.6

- [ ] Verify the package digest and make a backup. Use a spare project with MASTER low.
- [ ] Repeat the local WAV and three live station tests, then switch cities with a groove running. Record duration, station, device revision and any fault screen. Omit network names and codes.
- [ ] Complete the [device checklist](docs/hardware.md), including the earlier Wi-Fi keyboard and MIDI Learn reset paths, USB recovery, display, buttons and wireless load.
- [ ] Review the [release criteria](docs/release-review.md) and obtain owner approval. Rebuild and test the exact final package before replacing stable 0.8.5.
