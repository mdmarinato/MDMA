# MDMA · Performance tools

[Overview](../README.md) · [Build](build.md) · [Release notes](../downloads/v0.7.7/README.md) · [Roadmap](roadmap.md)

The screens show [0.8.0-rc2](candidate.md). The historical measurements below cover 0.7.7. Use 100 MHz in FM-1 Emu. The 0.7.7 updater ID is `FM-1_63770001`. The measurements below cover the emulator. A physical installation was reported for 0.6.2. Hardware validation of 0.7.7 is pending.

## First minute

1. Start playback. Tap EDIT and release it, then press REC to open MATRIX. Use OCT− or OCT+ until BASS appears.
2. Select slot 1 with SELECT. Set K1 to SINE, K2 to FLT, K3 to +24 and K4 to 1.0 Hz. The cutoff moves at 1 Hz. Set K3 to zero to hear the base sound again.
3. Tap REC to cycle through CONTOUR, TUNING, GROUPS, SCOPE, SYSTEM and back to MATRIX. HOME exits to LIST. From MAP, REC opens SCOPE directly and leaves the stage modulation page.
4. To check the overload protection during a set, open MIXER and press REC. This resets the peak timer. Check the late block counter in SYSTEM before and after the set.

| Matrix | Contour | Tuning |
| --- | --- | --- |
| ![Four modulation slots](screens/prisma-matrix.png) | ![Envelope controls](screens/prisma-contour.png) | ![Independent pitch class offsets](screens/prisma-tuning.png) |

| Groups | Scope | System |
| --- | --- | --- |
| ![Four drum mute groups](screens/prisma-groups.png) | ![Live stereo meters and spectrum](screens/prisma-scope.png) | ![Firmware and device diagnostics](screens/prisma-system.png) |

**Jump to a tool.** From any of the six tools, hold REC for 350 ms. Turn SELECT and release REC to enter the highlighted tool. In MATRIX and CONTOUR, use OCT− or OCT+ to change the layer without leaving the page or changing the tempo. PRESETS also works. In TUNING, GROUPS, SCOPE and SYSTEM, OCT and PRESETS are inactive.

## Modulation and tuning

Each of the six layers has four routes. The panel changes session controls. The audio service advances them once per 256-frame block. Routes start disabled and leave the stored mixer values intact.

| Control | Range or behavior |
| --- | --- |
| OCT− / OCT+ or PRESETS | Choose a layer. |
| SELECT | Choose one of four slots on that layer. |
| K1 | OFF, sine LFO, triangle LFO, envelope or velocity. |
| K2 | Volume, pan, filter, resonance, reverb send, delay send, phaser, saturation or pitch. Pitch acts on pitched oscillators. Noise remains unpitched. |
| K3 | Signed depth from −127 to +127. The mixer sums the routes and clamps each control. Pitch is limited to approximately ±11.6% in frequency. |
| K4 | LFO rate from 0.1 to 12.0 Hz in 0.1 Hz steps. Envelope and velocity ignore rate. |

In CONTOUR, K1–K4 set attack, decay, sustain and release. SELECT sets curvature and ALGORITHM sets amount. Set an ENV route with nonzero depth to hear it. A time setting specifies the number of control blocks for a full-range ramp, plus one block. Shorter level changes finish sooner. Manual gates sustain while held. Percussive triggers have a bounded hold. The graph is a schematic of the control envelope.

In TUNING, SELECT chooses one of twelve pitch classes and K1 adjusts it by up to 50 cents in either direction. Offsets repeat by octave. Incoming notes keep their MIDI note numbers. The outgoing MIDI stream does not transmit a tuning table.

## Live edits

- **Mute groups.** Set lane mutes on drum SEQ. In GROUPS, SELECT chooses a scene. Turn K1 clockwise to capture its six mute bits, counterclockwise to forget the group, or turn K2 to recall immediately. Stored groups apply at the start of a bar, including chained scenes. FREE leaves the current mutes in place. Groups follow the four scene names across cities during the session.
- **Undo.** On SEQ with no step held, press REC to undo the last step edit, applied draft, variation change or chain edit for the current city. On ARP, LFO undoes the last chain edit and stops the chain. Held-step REC keeps its original clear action. One gesture is retained. A load or reset invalidates undo.
- **Step memory.** MGR6 still reserves 16 persistent records across all cities. In SYSTEM turn K1 clockwise to enable 48 additional records in RAM. The first 16 slots remain persistent. RAM+ appears in SEQ. The number on SYSTEM counts overflow records. Clear those records before disabling expansion. Edits that toggle drum hits can still change the persistent pattern mask.
- **Session limits.** The extra 48 records are excluded from saves, POINT and JSON. Loading a set, restoring a POINT or rebuilding the city list can discard them. Modulation, tuning, mute groups and undo also stay outside the file format. Restarting clears all session settings. Export the original set before migration.

## Scope and diagnostics

SCOPE takes a 512-frame mono average before the device master control. The audio service publishes a complete snapshot, then stops writing until the panel consumes it. The panel draws 216 samples from a rising zero crossing when available. Twelve triangular-window Goertzel measurements cover selected frequencies from 86 Hz to 11.6 kHz. L and R show the individual channel peaks. These are relative digital indicators. Opposite-polarity channels can cancel in the trace.

SYSTEM reports the detected flash, firmware version, maximum audio service time, late blocks since boot, static RAM and pool use, longest display pass, maximum MIDI clock gap, largest difference between adjacent intervals and count of intervals over 1.5 times their predecessor. A MIDI Start resets the timing history. Continue excludes the pause. Rapid tempo changes can count as long intervals. These counters cannot identify the cause of a gap.

**Safe boot.** Hold HOME while starting the emulator, then release it when SYSTEM appears. This bypasses city loading, blocks city saves, POINT operations and USB city transfers, and leaves the existing flash contents intact. Restart normally to return. The platform's OCT− rescue path remains separate. The pinned Dinghy flash allow-list includes Puya P25Q80 and UC25HQ80. Unknown chips stay blocked.

## Processing under pressure

The original protection can fade out the room return, reduce active voices, lower drum processing to half or quarter rate and simplify insert effects. A halfway timer check can reduce drum rate within a burst. If the compact mixer still exceeds 82% of the block budget, the last tier fades the phaser to dry over eight blocks and uses an outer-band shelf in place of the four EQ bands. The panel shows SHELF / DRY PHS. Brightness, stereo movement and tails may change. Sustained low load allows the full path to return.

The mixer repaints individual columns and parameter cards. Melody SEQ refreshes the old and new playhead strips. Live updates slow from 40 ms to 80 or 125 ms under pressure. A complete RGB565 canvas remains available for full page changes. Its size and the remaining static memory are measured at link time.

## Emulator results

The 612,218-byte [firmware package](../downloads/v0.7.7/README.md) matches the [recorded SHA-256](../firmware/release.sha256). [FM-1 Emu](https://github.com/joakimeriksson/fm1-emu/tree/59842ca) ran with JIT and simulated LCD timing. The [budget tests](../firmware/tests/audio-budget.mjs) use the device timer. Each 256-frame block has 5,802.67 µs. Across all ten cases, 45,494 measured blocks met their deadlines. The test checks the setup and editing intervals separately.

| Clock | Case | Blocks | Late | Late during edits | Peak µs | Margin |
| ---: | --- | ---: | ---: | ---: | ---: | ---: |
| 60 MHz | Dry, 9 × 4 s | 6,205 | 0 | 0 | 4,963.71 | 14.46% |
| 60 MHz | EQ, 9 × 4 s | 6,204 | 0 | 0 | 4,470.75 | 22.95% |
| 60 MHz | Rolls, 8 s | 1,379 | 0 | 0 | 4,288.00 | 26.10% |
| 60 MHz | Stress, 40 s | 6,891 | 0 | 0 | 5,705.46 | 1.68% |
| 60 MHz | Matrix and Scope, 12 s | 2,068 | 0 | 0 | 5,689.50 | 1.95% |
| 100 MHz | Dry, 9 × 4 s | 6,205 | 0 | 0 | 4,831.96 | 16.73% |
| 100 MHz | EQ, 9 × 4 s | 6,205 | 0 | 0 | 4,527.67 | 21.97% |
| 100 MHz | Rolls, 8 s | 1,378 | 0 | 0 | 3,621.25 | 37.59% |
| 100 MHz | Stress, 40 s | 6,891 | 0 | 0 | 4,358.00 | 24.90% |
| 100 MHz | Matrix and Scope, 12 s | 2,068 | 0 | 0 | 4,265.33 | 26.49% |

The [perf-03 baseline](release-0.6.2.md) recorded 260 late blocks out of 6,629 in the 60 MHz stress case. This build recorded zero in 6,891. The smallest remaining margin was 1.68% in the stress case at 60 MHz. Prefer 100 MHz for evaluation. These runs measure simulated firmware execution. Host scheduling, analog output and sustained physical playback remain unverified.

The [host suite](../firmware/tests/run-all.sh) passed all 608 pattern comparisons, 65,536 EQ settings, 64 mute masks, MIDI, saving and rebooting after a factory reset with edited generated cities, City Designer round trips and the performance tools. Emulator checks covered both skins, [safe boot](screens/safe.png), POINT migration from 0.5.7 and non-silent stereo captures. The two-layer and six-layer captures had zero clipped samples with modulation off and on. [Reproduce the tests and export the WAVs](build.md#run-the-tests).

| Linker region | Used bytes | Capacity | Available |
| --- | ---: | ---: | ---: |
| Application | 292,932 | 581,564 | 49.6% |
| RAM code | 2,924 | 24,576 | 88.1% |
| Data and BSS | 58,688 | 98,304 | 40.3% |
| Pool | 144,992 | 344,064 | 57.9% |

The canvas occupies 115,200 bytes within the pool. The linker reserves 24,320 bytes for the user stack and 7,936 for the system stack. Actual stack peaks require hardware measurements.

### Emulator input checksums

```text
02b623a0d59d280ccbd37dc0d491f9b2295bee9f2ed71562fb1d79de61a34de6  fm1_web.wasm
0ed468667f668f3c471038ce6ba5cb4ac10bff51cb05b3b459552210e5d531d1  jit.js
```
