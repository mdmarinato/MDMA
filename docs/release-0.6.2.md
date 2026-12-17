# Historical measurements for MDMA 0.6.2

The [archived pre-release](https://github.com/mdmarinato/MDMA/tree/v0.6.2/downloads/v0.6.2), PR #13 and perf-03 share a version number. Their binaries differ. The results below describe experimental builds. For current tests, see the [0.7.7 measurements](lab.md).

To repeat the perf-03 tests, use a separate checkout of [01fbde4](https://github.com/mdmarinato/MDMA/tree/01fbde47deb5534e3798d0abba23692abc22fdf6) and its build guide. Earlier results are archived below.

## Verification

The 612,218-byte package still carries updater ID `FM-1_63620001`. Check the full digest before interpreting a test. [Build instructions](https://github.com/mdmarinato/MDMA/tree/01fbde47deb5534e3798d0abba23692abc22fdf6/docs/build.md) · [Branch checksum](https://github.com/mdmarinato/MDMA/tree/01fbde47deb5534e3798d0abba23692abc22fdf6/firmware/release.sha256)

| Source | SHA-256 |
| --- | --- |
| Public v0.6.2 | `06a11eaccc32647f5495429f0b2e7b2afa289601b578f36d100d68f3bde5334d` |
| PR #13 at `5b9f9179b54447fb08e229c966149b8910a96151` | `dd543fc6e183097096313fefd0955910995e89ae69a8ebba7839594a65a42036` |
| perf-03 | `0e6b52c13ef5a2e5b1c8d9c1717b4c63f673f24080664eea1596a0e7b20942b7` |

The final overload guard now uses one all-pass stage per channel instead of two. Normal operation still uses four stages. Full-drive saturation reduces the common factor in the table index and remainder, keeping integer interpolation. Check the audible phaser change on hardware before promotion.

### Earlier verification

- `make verify` passed 608 pattern comparisons, 64 mute masks, control and MIDI checks, PCM tests, saved data, failed writes and editor round trips. The C and browser decoders rejected the same malformed step fixtures, including duplicate keys.
- FM-1 Emu at 100 MHz exercised both skins, keys, LCD updates, saves, reboot, fills and a POINT created on 0.5.7.
- The [skin test](../firmware/tests/test-skins.c) compared a performance in Prisma with the same performance switching to Classic and back. The menu state, 106,496 stereo frames and serialized cities matched byte for byte. The delay test checked the first echo at 8,268 mixer samples at 60 BPM, the second echo and the return to idle.
- The unchanged City Designer was previously tested in Chromium at 360 and 1,100 CSS pixels for city creation, BPM and swing changes, a step toggle, JSON export and re-import, and simulated MIDI permission denial.

### Timing evidence

[FM-1 Emu](https://github.com/joakimeriksson/fm1-emu) revision `59842ca`, JIT enabled, timed LCD. The [audio tests](../firmware/tests/audio-budget.mjs) check for non-silent output and missed deadlines. Each 256-frame block has 5,802.67 µs at 544 timer ticks per frame and a 24 MHz timer.

| MHz | Workload | Blocks | Peak µs | Late during edits | Late during playback |
| ---: | --- | ---: | ---: | ---: | ---: |
| 60 | dry | 6,205 | 4,902.79 | 0 | 0 |
| 60 | eq | 6,205 | 4,483.21 | 0 | 0 |
| 60 | roll | 1,379 | 4,350.58 | 0 | 0 |
| 60 | stress | 6,629 | 6,164.00 | 0 | 260 |
| 100 | dry | 6,205 | 4,472.83 | 0 | 0 |
| 100 | eq | 6,206 | 4,536.42 | 0 | 0 |
| 100 | roll | 1,378 | 4,971.46 | 0 | 0 |
| 100 | stress | 6,891 | 4,281.12 | 0 | 0 |

In the same Node and WebAssembly setup the PR #13 stress baseline had 878 late blocks out of 6,011 at 60 MHz and 11 during edits. The candidate reduced the late fraction from 14.6% to 3.9%. At 100 MHz the baseline peaked at 4,278.50 µs and the candidate at 4,281.13 µs, leaving **26.22%** headroom. Use 100 MHz for emulator testing. These firmware timer counts exclude browser audio scheduling and cannot certify a physical FM-1. Keep six-layer testing, both skins, USB and TRS MIDI, backup, restore and rollback on the [hardware checklist](roadmap.md).

The emulator inputs can be identified with SHA-256.

```text
02b623a0d59d280ccbd37dc0d491f9b2295bee9f2ed71562fb1d79de61a34de6  fm1_web.wasm
0ed468667f668f3c471038ce6ba5cb4ac10bff51cb05b3b459552210e5d531d1  jit.js
```

## Earlier stabilization runs

These measurements predate perf-03. The original notes did not identify a package digest for this table.

The mixer updates drum gains on the original audio tick and calculates SPARKS pan once per hit. The candidate also reduces idle work, smooths bass retriggers and kick ducking and uses smaller effect buffers. On the host, the scripted performance produced the same stereo samples, navigation state and city records as commit `9a2ace1`. Switching skins during that performance also gave an identical result.

FM-1 Emu `59842ca` with JIT enabled produced zero late blocks across the four 100 MHz workloads. The stress margin rose from 4.75% to 9.10%. The proposed 20% margin remains open.

| 60 MHz workload | Blocks | Peak service time | Late blocks |
| --- | ---: | ---: | ---: |
| Default EQ | 6,204 | 5,783.92 µs | 0 |
| Adjusted EQ | 6,169 | 5,881.00 µs | 35 |
| Six drum lanes with rolls | 862 | 6,763.04 µs | 517 |
| Stress with EQ, rolls, FX and tempo sweep | 5,416 | 6,446.04 µs | 1,471 |

The table shows measurement windows. At 60 MHz the roll and stress setup phases also recorded 90 and 660 late blocks respectively. The separate playback profile passed at both clocks in silence, with PLAY and with six layers. It detected no short buffers or starvation. At 100 MHz the emulator skipped 81% idle time in silence, 49% with PLAY and 39% with all six layers.

Across nine four-second windows, adjusted EQ dropped from 102 late blocks at `9a2ace1` to 35. The adjusted EQ misses were one with drums, ten with six layers and 24 in PEAK.

Firefox previously reported audio thread overload despite zero firmware starvation. Browser scheduling and emulated firmware service time need separate checks.

## Design references

These projects informed design and test choices. The changes use MDMA's existing engines and interface code. No engines, graphics or source files were imported from the projects below.

| Revision reviewed | Decision for MDMA |
| --- | --- |
| [Felucca](https://github.com/hugelton/Felucca/tree/f5b8b5d84fa322ec662f8918d78701a7366345d9) | Bound new voice allocation under load and leave existing tails to decay. |
| [felucca-bsp](https://github.com/hugelton/felucca-bsp/tree/655e923a458d45725bedb1e233b6ba039222ff77) | Use the FM-1 DAC frame period for timing checks. |
| [Felucca-Engines](https://github.com/hugelton/Felucca-Engines/tree/9a304aac5b2c29b14f38b8c7777f2dea5531bb92) | Retain fixed-point synthesis and separate filter updates from per-sample work. |
| [Fune](https://github.com/hugelton/Fune/tree/18248e6ba2f2c8ca3704b8eb283f55db59b4a267) | Include effect processing in the heaviest regression case. |
| [Skiff](https://github.com/illuminus5/skiff/tree/8df2d05dd7ded400a22a272ad514db3619814a8b) | Keep focus, active bank and knob assignments visible on a small display. |
| [JIANT](https://github.com/juanjiant-bit/JIANT/tree/aeb9c54059558b12e8eb166d3982f9d302609411) | Show load diagnostics in calibration and test the display during playback. |
| [sloop-fm1](https://github.com/isod89/sloop-fm1/tree/bac9c05ea7627449405aa10e48da21d75b6c8c56) | Test slow clicks, reversals, independent knobs and bank changes. |

[Physical FM-1 checks and next steps](roadmap.md) · [Installation and recovery](install.md)

MDMA by [mdmarinato](https://github.com/mdmarinato)
