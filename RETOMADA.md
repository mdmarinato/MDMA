# MDMA 0.8.6-rc11 test handoff

[RC11 package and test order](downloads/v0.8.6-rc11/README.md) · [Software checks](docs/qualification.md) · [Previous RC10](downloads/v0.8.6-rc10/README.md)

Check the ENV and ADV headings in both skins on the device. Verify the full menu names and Reader announcements. The RC10 Bluetooth and USB headings remain unchanged.

## Before promoting 0.8.6

- [ ] Verify the package digest and make a backup. Use a spare project with MASTER low.
- [ ] Repeat the local WAV and three live station tests, then switch cities with a groove running. Record duration, station, device revision and any fault screen. Omit network names and codes.
- [ ] Complete the [device checklist](docs/hardware.md), including the earlier Wi-Fi keyboard and MIDI Learn reset paths, USB recovery, display, buttons and wireless load.
- [ ] Review the [release criteria](docs/release-review.md) and obtain owner approval. Rebuild and test the exact final package before replacing stable 0.8.5.
