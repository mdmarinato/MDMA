# MDMA 0.9.6 · ready for hardware testing

[Draft PR #36](https://github.com/mdmarinato/MDMA/pull/36) · [Firmware and editor](downloads/v0.9.6/README.md) · [Results](docs/qualification.md) · [Roadmap](docs/roadmap.md)

Keep `release/0.9.5` as the head of the unified draft. The test package is pinned at `cb4c17eb6edf0e34e93fba409123833eed398c20`. No stable tag or release was changed. Continue from the current branch head for documentation.

- 0.9.6 adds the startup voice, Vocal, a shared step strip, Fractal and splash-based colors on the FM-1 and web tools. GLO ends with five idle display and startup settings. The persistent preference does not change project data.
- The next gate is the [short FM-1 checklist](docs/hardware.md). Record cold-start behavior, audio deadlines, wireless stability and hardware revision. The [AC791N review](docs/ac791n.md) records engineering leads and what remains unconfirmed.
- Keep both 0.9.5 and 0.9.6 immutable. Pin a new package after any firmware change.

## MDMA 0.9.5 · verified software checkpoint

[Draft PR #36](https://github.com/mdmarinato/MDMA/pull/36) · [Test package and matching editor](downloads/v0.9.5/README.md) · [Physical checklist](docs/hardware.md)

The published 0.8.5 stays official. The 0.9.5 package at 0f92221 is frozen. Keep its bytes and editor pin intact. No release until hardware review.

- The PI32v2 rebuild matched the staged package. Host checks and 19 quick suites passed. Both skins covered 6,352 panel and help frames with zero text collisions. Timed LCD tests and all 13 Advanced sections passed in the emulator. Five save pairs stayed unchanged during section navigation.
- The Android Java and iOS Swift client decoders reconstructed 57,600 pixels each. Physical USB adapters, protected screens, speech and cable removal still need device tests. Hub background upload, preview and reset passed Chromium desktop and 320 px layouts.
- Sample uses the original 4,096-frame mono recording buffer. Lorenz integration, editing, loop playback, manual slices and automatically derived steps passed host checks. MIDI Monitor tracks three independent ports. Both are session features.
- Recheck Radio resets with a local WAV before the live stations. Check BLE MIDI, Classic audio, headphones with Wi-Fi off, the two startup orders of the experimental receiver and Wi-Fi combination, audio deadlines and physical LEDs. Do not infer wireless reliability from the host tests.
