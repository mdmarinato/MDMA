# MDMA 0.9.6 · release work in progress

[PR #36](https://github.com/mdmarinato/MDMA/pull/36) · [Release review](docs/release-review.md) · [Device checklist](docs/hardware.md)

Work on `release/0.9.5`. The public release is still 0.8.5. The earlier 0.9.6 test image at `cb4c17eb6edf0e34e93fba409123833eed398c20` predates these changes. Compare checksums even when the version string matches.

## Completed and verified

- [1949378](https://github.com/mdmarinato/MDMA/commit/1949378) added the Prisma split beam to the title and selected instrument where space permits. The Hub uses the same mark. Fractal keeps the triangle. Classic stays unmarked.
- The first revision passed 20 quick suites, 9,563 panel and Help frames, desktop and mobile Hub tests, timed LCD checks and 13 Advanced sections. Classic and Fractal LIST captures matched the earlier build pixel for pixel before the Classic alignment change. These results cover that revision only.
- Vocal decision confirmed. Keep the current local formant engine, default spoken startup and Silent Startup. No Chimera or Vocal Synth Engine integration.

## Changes under review

1. **Classic only** — Align play and pause, the 16 steps and BPM to rows 6–19. Both full and partial LCD draws use the same coordinates. Timed checks for running and paused states are written. Verify status badges and compare Prisma and Fractal against the previous run.
2. **Individual Vocals** — LIST already reads ALGORITHM and PRESETS. The editor discards both and the phrase, mode and controls are shared. Support both knobs in the editor, retain independent drafts and applied text, and recall pitch, speed, clarity, level and mode per city. Follow normal bar changes. Clear or remap the correct slots on reset, creation and deletion. Keep session data out of flash and backups.
3. **Whole phrases** — Manual triggers in BEAT currently stop at the first space. Distinguish manual playback from automatic word triggers. Verify SEL, apply and play, keyboard pitch, ONCE, LOOP, BEAT, stop and restart with multiword audio. Keep the transport advancing one word per beat outside manual playback. Check Help and Reader.

## Finish the official release

- Rebuild using `python3 firmware/build.py build --stage-release 0.9.6`. Verify memory limits, run `make quick`, the offline Chromium Hub check and both focused emulator checks from [qualification](docs/qualification.md). Refresh the 240 × 240 captures. Compare the final firmware against an independent rebuild. Never distribute the intermediate builds.
- Copy the verified firmware, memory report and SHA-256 manifests. Promote the release manifest, retire the candidate manifest and pin FM-1 Emu to the new binary commit. Update English README, install and recovery, downloads, controls, Vocal, skins, roadmap, credits, results, release notes and this checkpoint. Run `make check` and review the final diff.
- Update [PR #36](https://github.com/mdmarinato/MDMA/pull/36), wait for green checks and merge to `main`. Tag the verified merge as `v0.9.6`. Use the release workflow and verify the public firmware, SHA256SUMS, City Designer and raw mirror. Keep older downloads intact. Give the owner the final links and digest. The early test file has the same name.
- **Physical follow-up** — Verify speech and clicks at boot, city changes during playback, LCD and LEDs, long sessions, USB and mobile accessibility, Radio reconnects, Wi-Fi and Bluetooth. Record hardware revision and firmware hash. Review [AC791N notes](docs/ac791n.md) before optimization. The software checks do not certify hardware.

## MDMA 0.9.5 · verified software checkpoint

[Draft PR #36](https://github.com/mdmarinato/MDMA/pull/36) · [Test package and matching editor](downloads/v0.9.5/README.md) · [Physical checklist](docs/hardware.md)

The published 0.8.5 stays official. The 0.9.5 package at 0f92221 is frozen. Keep its bytes and editor pin intact. No release until hardware review.

- The PI32v2 rebuild matched the staged package. Host checks and 19 quick suites passed. Both skins covered 6,352 panel and help frames with zero text collisions. Timed LCD tests and all 13 Advanced sections passed in the emulator. Five save pairs stayed unchanged during section navigation.
- The Android Java and iOS Swift client decoders reconstructed 57,600 pixels each. Physical USB adapters, protected screens, speech and cable removal still need device tests. Hub background upload, preview and reset passed Chromium desktop and 320 px layouts.
- Sample uses the original 4,096-frame mono recording buffer. Lorenz integration, editing, loop playback, manual slices and automatically derived steps passed host checks. MIDI Monitor tracks three independent ports. Both are session features.
- Recheck Radio resets with a local WAV before the live stations. Check BLE MIDI, Classic audio, headphones with Wi-Fi off, the two startup orders of the experimental receiver and Wi-Fi combination, audio deadlines and physical LEDs. Do not infer wireless reliability from the host tests.
