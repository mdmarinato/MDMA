# 0.9.0-rc2 software qualification

[Candidate guide](production.md) · [Build instructions](build.md) · [Roadmap](roadmap.md) · [Device checks](hardware.md)

The candidate package contains 612,218 bytes and identifies as `FM-1_63900001`. Its [SHA-256](../firmware/candidate.sha256) is `22428d30808b0c983f15070c369d5b7dd697b172dcc4a0f38907deeb71109c8d`. The published 0.8.1 package is unchanged.

## Storage and host coverage

- The [fault tests](../firmware/tests/test-storage.c) cover five save kinds and three generation layouts. Simulated failed reads leave the erase count and both sectors unchanged. CRC, partial writes, interrupted erases and commit boundaries are exercised across A/B slots. The 0.6.2 orphaned-step test uses a synthetic image.
- The [USB simulation](../firmware/tests/test-integration.c) restored eight cities, phrase controls, the active city and all 64 edits across reboot without modifying POINT sectors. Tests include old versions, partial save isolation, downgrade, overflow, invalid settings and duplicate step keys. The [browser codec test](../firmware/tests/city-data.mjs) requires byte-for-byte C round trips.
- The test suite includes 608 reference pattern cases, 19 banks × four scenes under both normal and guarded playback, both display skins, timing, MIDI, filter sweeps, Studio controls and the embedded renderer. Clean JieLi builds reject implicit function declarations. Static use is 341,124 of 581,564 application bytes, 58,576 of 98,304 data/BSS bytes and 157,656 of 344,064 pool bytes. Runtime stack peaks remain unmeasured.

## FM-1 Emu timing

[Audio budget](../firmware/tests/audio-budget.mjs) with JIT and timed LCD. A block of 256 stereo frames has 5,802.67 µs. There were **zero late blocks** across 45,503 blocks from the ten original cases and 4,135 additional Studio blocks. All editing intervals also reported zero. Headroom is the minimum across sections of each workload.

| Workload | 60 MHz peak | Margin | Blocks | 100 MHz peak | Margin | Blocks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Dry | 3,874.21 µs | 33.23% | 6,206 | 3,601.58 µs | 37.93% | 6,208 |
| Eq | 4,087.00 µs | 29.57% | 6,207 | 3,548.38 µs | 38.85% | 6,208 |
| Roll | 4,381.17 µs | 24.50% | 1,379 | 3,561.08 µs | 38.63% | 1,378 |
| Stress | 5,113.50 µs | 11.88% | 6,891 | 3,538.67 µs | 39.02% | 6,891 |
| Lab | 5,073.83 µs | 12.56% | 2,068 | 3,290.92 µs | 43.29% | 2,067 |
| Studio | 5,095.08 µs | 12.19% | 2,068 | 3,499.92 µs | 39.68% | 2,067 |

The 0.8.1 minimum was 3.65% at 60 MHz and 18.98% at 100 MHz. The candidate meets the 10% and 20% targets for the measured sequences. These timings include adaptive quality reductions. Studio exercises all thirteen banks and ends on Live. An earlier development build missed 174 deadlines at 60 MHz before the guard changes. Under load the candidate keeps the requested delay with fixed attenuation. See the [guard tradeoffs](production.md#studio-and-live).

## Browser investigation

[Browser harness](../firmware/tests/browser-audio.py) on Linux x86-64, 100 MHz emulation, 44.1 kHz producer, 128-frame requests and 1,024-frame ahead setting. Each run covers eight simulated seconds of six-layer playback. Both engines compiled 1,071 JIT regions without errors.

| Engine | Audio seconds per wall second | Blocks | Short buffers | Starved | Late |
| --- | ---: | ---: | ---: | ---: | ---: |
| Chromium 156.0.8078.79 | 3.65× | 1,378 | 0 | 0 | 0 |
| Firefox 153.0 | 0.27× | 1,378 | 0 | 0 | 0 |

Firefox fell below real time in this environment. A slow producer can drain a real output buffer even with zero firmware misses. Prefer Chromium or use offline export on this setup. This measures headless render throughput. There is no physical audio device or AudioWorklet scheduling in the harness. The original browser, OS and output path still need reproduction.

## Sound and arrangements

On the emulator the six-layer RC1 and RC2 captures both measured −22.16 dBFS RMS and −8.63 dBFS peak with phrasing off. Neither clipped. The single Play case measured −23.75 and −23.76 dBFS RMS respectively. The table uses separate one-bar offline prints before the FM-1 volume control, except for Phrase which runs for four bars. FFmpeg measured integrated loudness and true peak. Welch spectra and left/right correlation use the unnormalized WAV files.

| Print | LUFS | dBTP | L/R correlation | Power above 5.5 kHz |
| --- | ---: | ---: | ---: | ---: |
| Mix | -13.53 | -0.24 | 0.966 | 0.2881% |
| Drums | -14.92 | -0.19 | 0.990 | 0.3802% |
| Drums-stride-2 | -14.91 | -0.22 | 0.990 | 0.1315% |
| Drums-stride-4 | -14.89 | -0.27 | 0.990 | 0.0057% |
| Bass | -19.51 | -10.83 | 0.955 | 0.0008% |
| Pluck | -29.51 | -15.07 | 0.936 | 0.0015% |
| Lead | -24.80 | -13.85 | 0.937 | 0.0608% |
| Amb | -22.93 | -8.89 | 0.844 | 0.0130% |
| Sparks | -24.31 | -8.75 | 0.895 | 0.0008% |
| Duck | -13.60 | -0.23 | 0.966 | 0.2912% |
| Energy | -14.23 | -0.89 | 0.812 | 0.3808% |
| Map | -14.48 | -0.43 | 0.924 | 0.2643% |
| Phrase | -12.18 | -0.25 | 0.915 | 0.2122% |

- All six stems shared the event timeline. WAV lengths matched 1, 2, 4, 8 and 16 bars. Lead MIDI follows the recorded gate ends. The SMF tests cover rests, ties, duplicate hits, retriggers, note-off ordering and exact bar length. Other gates are approximate. Independent ducking, energy and MAP renders changed the samples.
- The [editor test](../firmware/tests/browser-editor.py) loaded the standalone HTML from memory with no network access. Chromium and Firefox switched between the two loops, displayed the score, produced six stems and byte-identical MIDI, and fit a 375-pixel viewport.
- An RC1 comparison used the embedded renderer at commit `5c3179c`. With phrasing disabled, the serialized JSON, PCM samples and note events matched for one bar in each of 19 MGR6 cities and an eight-bar MGR7 demo. The test covers these inputs only.

### Four-bar timing and accents

The [recipe test](../firmware/tests/offline-export.mjs) rendered each of 16 recipes in all four scenes, once with the phrase bank off and once with the four-bar cycle, automatic density, accent 86 and reply 85. Both takes share the same variations, 132 BPM, tonic A and zero swing. All 128 renders passed the sample clipping and MIDI checks. The table counts distinct sequences across 64 cases per setting. Onsets use sixteenth-note positions. Intervals use successive pitch differences. Combined counts include velocity.

| Layer | Onsets off → on | Intervals off → on | Accents off → on | Combined off → on |
| --- | ---: | ---: | ---: | ---: |
| Bass | 2 → 2 | 8 → 8 | 2 → 2 | 8 → 8 |
| Pluck | 21 → 23 | 57 → 61 | 19 → 32 | 57 → 61 |
| Lead | 1 → 58 | 5 → 58 | 2 → 57 | 5 → 58 |

All 16 recipes had different Lead onset sequences in Groove. Some scenes share a sequence. These counts describe timing and pitch, without rating musical quality.

### Filter and processing experiments

- The [filter harness](../firmware/tests/test-response.c) swept low and high pass at three rates and checked the 110 Hz Acid high pass and 2.2 kHz delay low pass. After a 16,000 impulse at 60 BPM, late peaks across 19 banks ranged from 118 to 565 after three seconds and 0 to 1 in the last second. The timer stays at twelve seconds. The DC blocker runs at 11.025 kHz with a corner near 27 Hz.
- In the [offline experiment](../firmware/tests/measure-audio.py), a 4 kHz tone through linear reconstruction lost 3.70 dB with a −9.29 dBc image. Two 31-tap half-band stages lost 0.04 dB with a −48.23 dBc image and would add 45 frames of causal delay. A saturated 2.4 kHz sine had −13.31 dBc nonharmonic content at 11.025 kHz and −24.00 dBc at 22.05 kHz. These are signal experiments. The realtime mixer keeps its existing rate and interpolation. Changing bass, delay and room processing rates independently still needs target CPU measurements.

## Remaining evidence

The original affected 0.6.2 snapshot, actual Firefox output device, hardware MIDI and audio capture, recovery, long sessions and a physical power cycle are outstanding. Further work includes additional bass motifs, hardware evaluation of higher-rate processing and a listening comparison of the optional effects. Keep the published firmware available until the device checks pass.
