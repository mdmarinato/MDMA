# MDMA software qualification

## 0.8.5-rc1 device candidate

[Package and first listening test](../downloads/v0.8.5-rc1/README.md) · [Development log](progress.md)

SHA-256 `4cee9f708d4fa5c0395ffed8fecb8ca19202296f2d5faed49f1eb08766ad848e`. The package contains 612,218 bytes. Physical validation is pending. Studio reached 11.09% margin at 60 MHz. City 16 reached 11.09% at 60 MHz and 43.56% at 100 MHz. Stress remains close to the 10% threshold.

### Candidate timing and memory

A clean JieLi build matched the package downloaded from GitHub. All eight quick checks, the host suite and all 20 emulator jobs passed. The 14 timed workloads covered **60,662 blocks with zero late blocks**. Both Studio workloads verify all 56 controls before timing. The City test runs for 32 seconds with both cycles at 16 bars.

| Workload | 60 MHz peak | Margin | Blocks | 100 MHz peak | Margin | Blocks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Dry | 3,958.62 µs | 31.78% | 6,207 | 3,451.75 µs | 40.51% | 6,208 |
| EQ | 4,180.17 µs | 27.96% | 6,206 | 3,486.88 µs | 39.91% | 6,207 |
| Roll | 4,469.88 µs | 22.97% | 1,379 | 3,438.17 µs | 40.75% | 1,378 |
| Stress | 5,217.88 µs | 10.08% | 6,891 | 3,420.21 µs | 41.06% | 6,891 |
| Lab | 5,040.12 µs | 13.14% | 2,068 | 3,051.83 µs | 47.41% | 2,067 |
| Studio | 5,159.17 µs | 11.09% | 2,067 | 3,366.25 µs | 41.99% | 2,068 |
| City 16 | 5,158.96 µs | 11.09% | 5,512 | 3,275.12 µs | 43.56% | 5,513 |

The smallest margin was 10.08% at 60 MHz, leaving 4.52 µs before the 5,222.4 µs acceptance ceiling. At 100 MHz the minimum was 39.91%. Keep load protection enabled. The emergency tier drops resonance, keeps the filter sweep and skips extra drum transient shaping. Recovery requires eight consecutive seconds below or at 60% of the block budget.

The application uses 350,712 of 581,564 bytes, RAM code 2,924 of 24,576, data and BSS 58,640 of 98,304 and the pool 157,664 of 344,064. The linker report does not measure the stack high-water mark.

### Candidate saves and arrangements

- A regression test checks that saving one city after a reset cannot lift the pending project conversion guard. The host suite covered corrupt newer city backups in both slot orders, committed deletions, unavailable flash, an eight-city MGR7 USB round trip with 64 edits, and restoration of the MGR6 image. The project codecs agreed on PHR3 and rejected incorrectly labelled records.
- The 19 one-bar MGR6 reference mixes, note events and gate endings matched the published 0.8.2 renderer byte for byte. With both City 4 cycles enabled, 16 recipes × 4 scenes produced 64 distinct Bass onset lists and 64 distinct Lead onset lists at 132 beats per minute with zero swing. This measures timing diversity. Listening remains a device check.
- Twelve four-bar full mixes compare Groove and Tension in Babilônia and São Paulo with either bank alone or both. Each pair was matched to within 0.001 dB RMS. Reproduce them with the [listening commands](build.md#candidate-listening-checks).
- All 28 measured WAV files stayed within the sample range. City 16 measured −12.25 LUFS and −0.20 dBTP. The separate processed master test measured −13.18 LUFS and −1.32 dBTP. Each colour control changed its solo waveform while keeping note events intact.
- The hardware output remains stereo at 44.1 kHz. Offline synthetic saturation trials at 11.025, 22.05 and 44.1 kHz measured nonharmonic energy at −13.31, −24.00 and −54.99 dBc. A 750 ms mono delay alone needs about 16.5, 33.1 and 66.2 kB respectively. The instrument retains the 11.025 kHz mixer and selective oversampling. These synthetic trials do not establish on-device headroom for a faster mixer.

### Candidate browser results

The standalone editor passed offline rendering, MIDI, matched playback and the 375-pixel layout in Chromium 156 and Firefox 162. The separate headless emulator test used Linux x86-64, 100 MHz, 44.1 kHz, 128-frame requests and 1,024 frames of buffering. Each pass rendered 1,378 firmware blocks with zero late blocks, short renders or internal starvation. The queue estimates use elapsed render times and exclude the operating system audio device.

| Run | Browser | Speed | 99th percentile request | Estimated queue gaps |
| --- | --- | ---: | ---: | ---: |
| First pass | Chromium 156 | 2.54× | 4.0 ms | 1 |
| First pass | Firefox 162 | 2.04× | 4.0 ms | 0 |
| First pass | Firefox 162 with optimizing compiler requested | 1.28× | 11.0 ms | 64 |
| Repeat | Chromium 156 | 1.84× | 5.6 ms | 0 |
| Repeat | Firefox 162 | 1.47× | 9.0 ms | 28 |
| Repeat | Firefox 162 with optimizing compiler requested | 1.25× | 10.0 ms | 27 |

Both engines rendered faster than real time on average. The first pass ran alongside host tests. The repeat ran separately. Firefox had more estimated queue gaps in the repeat, even with a fresh profile. These are simulated gaps, distinct from missed firmware deadlines. Use Chromium at 100 MHz or offline rendering for comparisons. Playback on the originally affected browser and audio device still needs testing.

## 0.8.2 software qualification

[Studio and project guide](production.md) · [Build instructions](build.md) · [Roadmap](roadmap.md) · [Device checks](hardware.md)

The 0.8.2 package contains 612,218 bytes and identifies as `FM-1_63770001`. Its [SHA-256](../firmware/release.sha256) is `30f0c85850e09ba723bad96080dc68e1860c5cc17366dffd40b8494b3db2d656`.

## Storage and host coverage

- The [fault tests](../firmware/tests/test-storage.c) cover five save kinds and three generation layouts. Simulated failed reads leave the erase count and both sectors unchanged. CRC, partial writes, interrupted erases and commit boundaries are exercised across A/B slots. The 0.6.2 orphaned-step test uses a synthetic image.
- The [USB simulation](../firmware/tests/test-integration.c) restored eight cities, phrase controls, the active city and all 64 edits across reboot without modifying POINT sectors. Tests include old versions, partial save isolation, downgrade, overflow, invalid settings and duplicate step keys. The [browser codec test](../firmware/tests/city-data.mjs) requires byte-for-byte C round trips.
- The test suite includes 608 reference pattern cases, 19 banks × four scenes under both normal and guarded playback, both display skins, timing, MIDI, filter sweeps, Studio controls and the embedded renderer. Clean JieLi builds reject implicit function declarations. Static use is 345,644 of 581,564 application bytes, 58,592 of 98,304 data/BSS bytes and 157,664 of 344,064 pool bytes. Runtime stack peaks remain unmeasured.

## Display checks

The [LCD tour](../firmware/tests/test-lcd.mjs) ran on both skins. It checked the NEXT banner during navigation, cancellation and the bar transition, the stationary title in safe mode, and the separation between the list and the footer on all eleven GLOBAL settings. The [panel tests](../firmware/tests/test-panel.c) check that a queued change closes old save and reset prompts without writing flash. The [visual guide](screens.md) uses captures from the packaged firmware.

## FM-1 Emu timing

[Audio budget](../firmware/tests/audio-budget.mjs) with JIT and timed LCD. A block of 256 stereo frames has 5,802.67 µs. There were **zero late blocks** across 49,638 measured blocks. All editing intervals also reported zero. Each row shows the highest block time and lowest margin for that workload.

| Workload | 60 MHz peak | Margin | Blocks | 100 MHz peak | Margin | Blocks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Dry | 3,923.38 µs | 32.39% | 6,207 | 3,641.21 µs | 37.25% | 6,208 |
| Eq | 4,135.88 µs | 28.72% | 6,207 | 3,569.62 µs | 38.48% | 6,207 |
| Roll | 4,453.50 µs | 23.25% | 1,379 | 3,468.12 µs | 40.23% | 1,378 |
| Stress | 5,188.88 µs | 10.58% | 6,891 | 3,942.62 µs | 32.05% | 6,891 |
| Lab | 5,183.17 µs | 10.68% | 2,068 | 3,325.67 µs | 42.69% | 2,067 |
| Studio | 5,214.92 µs | 10.13% | 2,067 | 3,699.08 µs | 36.25% | 2,068 |

**Studio at 60 MHz is close to the limit.** The observed peak was 5,214.917 µs against a 5,222.4 µs ceiling for 10% headroom. The Lab workload verifies all 24 modulation routes in memory. Studio waits for queued encoder turns and checks all 56 Studio settings before measuring. The previous driver could spill turns into the next bank. Its Studio timings are not directly comparable.

The 0.8.1 minimum was 3.65% at 60 MHz and 18.98% at 100 MHz. The release meets the 10% and 20% targets for the measured sequences. These timings include adaptive quality reductions. Studio exercises all fourteen banks and ends on Live. An earlier development build missed 174 deadlines at 60 MHz before the guard changes. Under load the release keeps the requested delay with fixed attenuation. See the [guard tradeoffs](production.md#studio-and-live).

## Browser investigation

[Browser harness](../firmware/tests/browser-audio.py) on Linux x86-64, 100 MHz emulation, 44.1 kHz producer, 128-frame requests and 1,024-frame ahead setting. Each run covers eight simulated seconds of six-layer playback. Chromium compiled 1,110 JIT regions and Firefox compiled 1,110. Both reported zero compile errors.

| Engine | Audio seconds per wall second | Blocks | Short buffers | Starved | Late |
| --- | ---: | ---: | ---: | ---: | ---: |
| Chromium 156.0.8078.79 | 1.75× | 1,378 | 0 | 0 | 0 |
| Firefox 153.0 | 0.15× | 1,378 | 0 | 0 | 0 |

Firefox 153 fell below real time on this host. The [RC3 run](https://github.com/mdmarinato/MDMA/blob/1116b6d/docs/qualification.md) used Firefox 162. Firmware, browser and host load differ between runs. This measures headless throughput without an audio device or AudioWorklet scheduling. The original playback report still needs a test on the affected setup.

## Sound and arrangements

On the emulator the 0.8.2 six-layer capture measured −22.16 dBFS RMS and −8.63 dBFS peak with phrasing off. The two-layer Play case measured −23.75 dBFS RMS. Neither clipped. The table uses the existing offline measurements from the unchanged RC4 renderer. They use separate one-bar offline prints before the FM-1 volume control, except for the four-bar Phrase and Bass / Synth comparisons. FFmpeg measured integrated loudness and true peak. Welch spectra and left/right correlation use the unnormalized WAV files.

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
| Phrase + Bass / Synth | -12.34 | -0.23 | 0.913 | 0.2161% |
| Bass line | -22.83 | -10.52 | 0.946 | 0.0006% |
| Bass with body | -22.68 | -10.96 | 0.946 | 0.0004% |
| Lead line | -29.77 | -17.07 | 0.933 | 0.0511% |
| Lead with triangle | -30.38 | -22.13 | 0.944 | 0.0088% |

- All six stems shared the event timeline. WAV lengths matched 1, 2, 4, 8 and 16 bars. Bass and Lead MIDI follow the recorded gate ends. The SMF tests cover rests, ties, duplicate hits, retriggers, note-off ordering and exact bar length. Other gates are approximate. Independent ducking, energy and MAP renders changed the samples.
- The [editor test](../firmware/tests/browser-editor.py) loaded the standalone HTML from memory with no network access. Chromium and Firefox switched between the two loops, checked score changes, combined RMS matching and a separate Groove/Tension comparison, preserved the source project, produced six stems and byte-identical MIDI, and fit a 375-pixel viewport.
- The RC3 development comparison used the RC2 renderer at commit `38cd2e9`. With bank 14 disabled, the serialized JSON, PCM samples and note events matched for one bar in each of 19 MGR6 cities and an eight-bar MGR7 demo. The test covers these inputs only.

### Four-bar timing and accents

The [recipe test](../firmware/tests/offline-export.mjs) rendered each of 16 recipes in all four scenes, once with both banks off and once with four-bar Lead and Bass cycles, automatic density, accent 86, reply 85, glide 72, body 82 and triangle 88. Both takes share the same variations, 132 BPM, tonic A and zero swing. All 128 renders passed the sample clipping and MIDI checks. The table counts distinct sequences across 64 cases per setting. Onsets use sixteenth-note positions. Intervals use successive pitch differences. Combined counts include velocity.

| Layer | Onsets off → on | Intervals off → on | Accents off → on | Combined off → on |
| --- | ---: | ---: | ---: | ---: |
| Bass | 2 → 62 | 8 → 62 | 2 → 61 | 8 → 62 |
| Pluck | 21 → 23 | 57 → 61 | 19 → 32 | 57 → 61 |
| Lead | 1 → 58 | 5 → 58 | 2 → 57 | 5 → 58 |

All 16 recipes had different Bass and Lead onset sequences in Groove. Babilônia and São Paulo have identical Bass onsets for Groove and Tension within each city. Babilônia also repeats its Lead rhythm in that pair. Use **Compare scenes** to hear the remaining differences. The analysis report lists these groups under `sharedOnsets` by bank and zero-based scene index. The counts describe the measured inputs and do not rate musical quality.

### Filter and processing experiments

- The [filter harness](../firmware/tests/test-response.c) swept low and high pass at three rates and checked the 110 Hz Acid high pass and 2.2 kHz delay low pass. After a 16,000 impulse at 60 BPM, late peaks across 19 banks ranged from 118 to 565 after three seconds and 0 to 1 in the last second. The timer stays at twelve seconds. The DC blocker runs at 11.025 kHz with a corner near 27 Hz.
- In the [offline experiment](../firmware/tests/measure-audio.py), a 4 kHz tone through linear reconstruction lost 3.70 dB with a −9.29 dBc image. Two 31-tap half-band stages lost 0.04 dB with a −48.23 dBc image and would add 45 frames of causal delay. A saturated 2.4 kHz sine had −13.31 dBc nonharmonic content at 11.025 kHz and −24.00 dBc at 22.05 kHz. These are signal experiments. The realtime mixer keeps its existing rate and interpolation. Changing bass, delay and room processing rates independently still needs target CPU measurements.

## Remaining evidence

The original affected 0.6.2 snapshot, actual Firefox output device, hardware MIDI and audio capture, recovery, long sessions and a physical power cycle are outstanding. Further work includes a review of the remaining shared rhythms, hardware evaluation of higher-rate processing and a listening comparison of the optional effects. Keep the published firmware available until the device checks pass.
