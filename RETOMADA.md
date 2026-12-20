# MDMA 0.8.6-rc9 test handoff

[RC9 package and test order](downloads/v0.8.6-rc9/README.md) · [Software checks](docs/qualification.md) · [Previous RC8](downloads/v0.8.6-rc8/README.md)

The owner reported playback on the previous build for all presets except Full Radio. RC9 removes that preset, labels alternate streams and restores the splash credit beside the browser logo. It retains the RC8 power checks and redraw changes. The cause of the earlier resets remains unconfirmed.

## Before promoting 0.8.6

- [ ] Verify the package digest and make a backup. Use a spare project with MASTER low.
- [ ] Repeat the local WAV and three live station tests, then switch cities with a groove running. Record duration, station, device revision and any fault screen. Omit network names and codes.
- [ ] Complete the [device checklist](docs/hardware.md), including the earlier Wi-Fi keyboard and MIDI Learn reset paths, USB recovery, display, buttons and wireless load.
- [ ] Review the [release criteria](docs/release-review.md) and obtain owner approval. Rebuild and test the exact final package before replacing stable 0.8.5.
