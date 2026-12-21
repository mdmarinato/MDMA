# MDMA 0.9.6 · release work in progress

[PR #36](https://github.com/mdmarinato/MDMA/pull/36) · [Release review](docs/release-review.md) · [Device checklist](docs/hardware.md)

Work on `release/0.9.5`. The public release is still 0.8.5. The earlier 0.9.6 test image at `cb4c17eb6edf0e34e93fba409123833eed398c20` predates these changes. Compare checksums even when the version string matches.

- **Done** — Added the Prisma split beam to the LCD and Hub. Kept the Fractal triangle and left Classic unmarked. The first revision passed 20 quick suites, desktop and mobile Hub tests, timed LCD checks and 13 Advanced sections. Classic and Fractal LIST captures matched the earlier build pixel for pixel.
- **Vocal** — Keep the current formant engine. No Chimera or Vocal Synth Engine integration. Fix ALGORITHM and PRESETS in the text editor and LIST. Give each city an independent phrase, draft, mode and four controls for this session. Cover switching at a bar, city removal and reset. Verify that applying a phrase and manual playback reach the last word even in BEAT. Keep one word per beat during automatic playback.
- **Header** — Align play and pause, the 16 steps and BPM together on all three skins. Check long titles, status flags and partial LCD redraws.
- **Publish** — Rebuild after the corrections. Check multiword audio, city recall, all skins and the package. Refresh images, hashes, English guides and release notes. Merge #36 into main after CI, tag v0.9.6 and verify the three public downloads. Record any remaining hardware checks separately.

## MDMA 0.9.5 · verified software checkpoint

[Draft PR #36](https://github.com/mdmarinato/MDMA/pull/36) · [Test package and matching editor](downloads/v0.9.5/README.md) · [Physical checklist](docs/hardware.md)

The published 0.8.5 stays official. The 0.9.5 package at 0f92221 is frozen. Keep its bytes and editor pin intact. No release until hardware review.

- The PI32v2 rebuild matched the staged package. Host checks and 19 quick suites passed. Both skins covered 6,352 panel and help frames with zero text collisions. Timed LCD tests and all 13 Advanced sections passed in the emulator. Five save pairs stayed unchanged during section navigation.
- The Android Java and iOS Swift client decoders reconstructed 57,600 pixels each. Physical USB adapters, protected screens, speech and cable removal still need device tests. Hub background upload, preview and reset passed Chromium desktop and 320 px layouts.
- Sample uses the original 4,096-frame mono recording buffer. Lorenz integration, editing, loop playback, manual slices and automatically derived steps passed host checks. MIDI Monitor tracks three independent ports. Both are session features.
- Recheck Radio resets with a local WAV before the live stations. Check BLE MIDI, Classic audio, headphones with Wi-Fi off, the two startup orders of the experimental receiver and Wi-Fi combination, audio deadlines and physical LEDs. Do not infer wireless reliability from the host tests.
