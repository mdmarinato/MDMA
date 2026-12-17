# 0.9.0-rc1 software qualification

[Candidate guide](production.md) · [Build instructions](build.md) · [Roadmap](roadmap.md) · [Device checks](hardware.md)

The candidate package contains 612,218 bytes and identifies as `FM-1_63900001`. Its [SHA-256](../firmware/candidate.sha256) is `7e9dfc563d07a8a03ef36b7aa525b70c0a976e038c9490428b9d62e08cd16035`. The published 0.8.1 package is unchanged.

## Storage and host coverage

- The [fault tests](../firmware/tests/test-storage.c) cover five save kinds and three generation layouts. Simulated failed reads leave the erase count and both sectors unchanged. CRC, partial writes, interrupted erases and commit boundaries are exercised across A/B slots. The 0.6.2 orphaned-step test uses a synthetic image.
- The [USB simulation](../firmware/tests/test-integration.c) restored eight cities, the active city and 64 edits across reboot without modifying POINT sectors. Tests include old versions, partial save isolation, downgrade, overflow, invalid settings and duplicate step keys. The [browser codec test](../firmware/tests/city-data.mjs) requires byte-for-byte C round trips.
- The test suite includes 608 reference pattern cases, 19 banks × four scenes under both normal and guarded playback, both display skins, timing, MIDI, filter sweeps, Studio controls and the embedded renderer. Clean JieLi builds reject implicit function declarations. Static use is 339,888 of 581,564 application bytes, 58,576 of 98,304 data/BSS bytes and 157,648 of 344,064 pool bytes. Runtime stack peaks remain unmeasured.

## FM-1 Emu timing

[Audio budget](../firmware/tests/audio-budget.mjs) with JIT and timed LCD. A block of 256 stereo frames has 5,802.67 µs. There were **zero late blocks** across 45,501 blocks from the ten original cases and 4,135 additional Studio blocks. All editing intervals also reported zero. Headroom is the minimum across sections of each workload.

| Workload | 60 MHz peak | Margin | Blocks | 100 MHz peak | Margin | Blocks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Dry | 3,926.00 µs | 32.34% | 6,206 | 3,613.58 µs | 37.73% | 6,208 |
| Eq | 4,097.88 µs | 29.38% | 6,206 | 3,587.33 µs | 38.18% | 6,207 |
| Roll | 4,412.04 µs | 23.97% | 1,379 | 3,578.71 µs | 38.33% | 1,378 |
| Stress | 5,152.62 µs | 11.20% | 6,891 | 3,346.62 µs | 42.33% | 6,891 |
| Lab | 5,121.08 µs | 11.75% | 2,068 | 3,327.17 µs | 42.66% | 2,067 |
| Studio | 5,047.33 µs | 13.02% | 2,067 | 3,157.58 µs | 45.58% | 2,068 |

The 0.8.1 minimum was 3.65% at 60 MHz and 18.98% at 100 MHz. The candidate meets the 10% and 20% targets for the measured sequences. These timings include adaptive quality reductions. Studio exercises all twelve banks and ends on Live. Its first 60 MHz trial produced 174 late blocks. Under load the candidate keeps the requested delay with fixed attenuation. See the [guard tradeoffs](production.md#studio-and-live).

## Browser investigation

[Browser harness](../firmware/tests/browser-audio.py) on Linux x86-64, 100 MHz emulation, 44.1 kHz producer, 128-frame requests and 1,024-frame ahead setting. Each run covers eight simulated seconds of six-layer playback. Both engines compiled 1,123 JIT regions without errors.

| Engine | Audio seconds per wall second | Blocks | Short buffers | Starved | Late |
| --- | ---: | ---: | ---: | ---: | ---: |
| Chromium 156.0.8078.79 | 3.10× | 1,378 | 0 | 0 | 0 |
| Firefox 153.0 | 0.24× | 1,378 | 0 | 0 | 0 |

Firefox fell below real time in this environment. A slow producer can drain a real output buffer even with zero firmware misses. Prefer Chromium or use offline export on this setup. This measures headless render throughput. There is no physical audio device or AudioWorklet scheduling in the harness. The original browser, OS and output path still need reproduction.

## Sound and arrangements

During the level-matched comparison with 0.8.1, the raw six-layer capture measured −22.16 dBFS RMS and −8.63 dBFS peak on the candidate versus −22.08 and −8.79 on the reference. Neither clipped. The figures below use a separate one-bar offline render before the FM-1 volume control. They describe that phrase only. FFmpeg measured integrated loudness and true peak. Welch spectra and left/right correlation use the unnormalized WAV files.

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

- All six stems shared the note event timeline. WAV lengths matched 1, 2, 4, 8 and 16 bars. MIDI contains percussive and melodic note starts. The continuous drone and articulation remain audio-only. Independent ducking, energy and MAP renders changed the samples.
- In a normalized 132 BPM comparison of 16 recipes × four scenes, the number of distinct one-bar onset, interval and accent combinations went from **1 to 8 for Bass**, **2 to 5 for Lead** and **58 to 57 for Pluck**. Pluck onset patterns rose from 8 to 17. Lead still has one onset pattern. The evidence supports more bass movement and different lead intervals. It does not establish distinct phrasing for every city. Existing saved variations are preserved.
- The [filter harness](../firmware/tests/test-response.c) swept low and high pass at three rates and checked the 110 Hz Acid high pass and 2.2 kHz delay low pass. After a 16,000 impulse at 60 BPM, late peaks across 19 banks ranged from 118 to 565 after three seconds and 0 to 1 in the last second. The timer stays at twelve seconds. The DC blocker runs at 11.025 kHz with a corner near 27 Hz.
- In the [offline experiment](../firmware/tests/measure-audio.py), a 4 kHz tone through linear reconstruction lost 3.70 dB with a −9.29 dBc image. Two 31-tap half-band stages lost 0.04 dB with a −48.23 dBc image and would add 45 frames of causal delay. A saturated 2.4 kHz sine had −13.31 dBc nonharmonic content at 11.025 kHz and −24.00 dBc at 22.05 kHz. These are signal experiments. The realtime mixer keeps its existing rate and interpolation. Changing bass, delay and room processing rates independently still needs target CPU measurements.

## Remaining evidence

The original affected 0.6.2 snapshot, actual Firefox output device, hardware MIDI and audio capture, recovery, long sessions and a physical power cycle are outstanding. Further work includes more distinct Lead rhythms, phrasing tests over multiple bars, hardware evaluation of higher-rate processing and a listening comparison of the optional effects. Keep the published firmware available until the device checks pass.
