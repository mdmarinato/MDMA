# MDMA software qualification

## 0.8.5-rc4 in development

[Test package](../downloads/v0.8.5-rc4/README.md) · [Firmware commit](https://github.com/mdmarinato/MDMA/commit/ecc134736c9ea4f50bdc65795b9457ad63b715bd) · [FM-1 checks still open](hardware.md#085-rc4-trial)

`mdma-0.8.5-rc4.fwsc` · SHA-256 `9478a427a53531656884e16516b4254668036d7a0329bdc2acda4ecb5f867748`

| Workload | 60 MHz peak | Margin | Blocks | 100 MHz peak | Margin | Blocks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Dry | 3,717.58 µs | 35.93% | 6,206 | 3,479.04 µs | 40.04% | 6,207 |
| EQ | 3,832.04 µs | 33.96% | 6,206 | 3,508.21 µs | 39.54% | 6,207 |
| Roll | 4,104.75 µs | 29.26% | 1,379 | 2,944.79 µs | 49.25% | 1,378 |
| Stress | 4,642.96 µs | 19.99% | 6,891 | 3,790.25 µs | 34.68% | 6,891 |
| Lab | 4,456.33 µs | 23.20% | 2,068 | 3,036.29 µs | 47.67% | 2,067 |
| Studio | 4,621.50 µs | 20.36% | 2,067 | 3,206.25 µs | 44.75% | 2,068 |
| City 16 | 4,643.04 µs | 19.98% | 5,512 | 3,574.29 µs | 38.40% | 5,513 |
| Live | 4,084.21 µs | 29.61% | 1,380 | 2,968.08 µs | 48.85% | 1,380 |

22 emulator jobs passed with zero late blocks in 63,420 timed blocks.
Minimum margin at 60 MHz was 19.98%.
Minimum margin at 100 MHz was 34.68%.

### Live controls and regression checks

- The build reproduced the 612,218-byte package. The application uses 365,444 of 581,564 bytes, RAM code 2,924 of 24,576 bytes, data and BSS 58,784 of 98,304 bytes and the pool 157,664 of 344,064 bytes.
- All eight quick checks and the full host suite passed. Coverage includes recording two hits on one step, bass octave, cancel, undo and redo, full step storage, clipboard isolation, draft safety, envelope linking and full routes. The 19-bank, four-scene PCM tests matched the normal and guarded reference fingerprints.
- Timed LCD and input checks passed in both skins. The new tests cover a held key in MIXER, bank restoration, manual ARP scenes across bars, persistent rhythm choices, recording and the new tool shortcuts. The migration run recovered interrupted writes and returned both RC2 formats to RC2 with edits and the city backup intact. An additional RC3 → RC4 → RC3 MGR7 round trip also preserved the edited kick, the previous save sector and the city backup.
- The adaptive [RC3 comparison](build.md#run-the-tests) used 352,768 stereo frames per case. PLAY and six-layer playback matched sample for sample at 60 MHz. At 100 MHz the respective RMS changes were −0.0214 dB and −0.0002 dB. Neither capture clipped. These measurements do not establish a perceptual match on hardware.
- City Designer matched all 19 RC3 MGR6 mixes and note streams. Offline WAV and MIDI tests, mock SysEx, paste, rotation, score, stems and narrow-screen tests passed in Chromium 156 and Firefox 153.

### Browser audio throughput

At 100 MHz, each headless run produced 1,378 blocks with no firmware overruns, starvation or short buffers. Chromium 156 reached 3.36× real time with zero simulated queue gaps. Firefox 153 reached 0.24× with 1,950 simulated gaps, and 0.25× with 1,947 gaps when requesting optimizing JIT. Prefer Chromium for emulation in this environment. These are producer measurements in the cloud. The physical FM-1 and the user's Firefox audio device require separate checks.

## 0.8.5-rc3 previous test

[Test firmware and setup](../downloads/v0.8.5-rc3/README.md) · Built on [PR #27 at 4f705ef](https://github.com/mdmarinato/MDMA/commit/4f705ef). The [development checksum](../downloads/v0.8.5-rc3/SHA256SUMS) is `bba2937ba9ca839b769b8163656953f1da959b5815336a6f674cb278212acbdf`. The player confirmed playback and sound on the FM-1. [Further checks](hardware.md#085-rc3-trial) remain open.

### Development timing and memory

| Workload | 60 MHz peak | Margin | Blocks | 100 MHz peak | Margin | Blocks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Dry | 3,701.54 µs | 36.21% | 6,207 | 3,575.46 µs | 38.38% | 6,208 |
| EQ | 3,769.46 µs | 35.04% | 6,205 | 3,536.75 µs | 39.05% | 6,207 |
| Roll | 4,088.46 µs | 29.54% | 1,379 | 2,936.62 µs | 49.39% | 1,378 |
| Stress | 4,634.46 µs | 20.13% | 6,891 | 3,745.42 µs | 35.45% | 6,891 |
| Lab | 4,383.62 µs | 24.45% | 2,068 | 2,979.29 µs | 48.66% | 2,067 |
| Studio | 4,594.92 µs | 20.81% | 2,067 | 3,363.88 µs | 42.03% | 2,068 |
| City 16 | 4,608.29 µs | 20.58% | 5,513 | 3,329.04 µs | 42.63% | 5,513 |
| Live | 4,058.04 µs | 30.07% | 1,380 | 3,079.04 µs | 46.94% | 1,380 |

22 emulator jobs passed with zero late blocks in 63,422 timed blocks.
Minimum margin at 60 MHz was 20.13%.
Minimum margin at 100 MHz was 35.45%.

The same stress scene remains the limiting case. Compared with RC2, minimum headroom fell by 0.40 percentage points at 60 MHz and rose by 0.25 at 100 MHz. Both exceed the 10% and 20% targets. Live measures a six-layer pass with four EDIT gestures and release. No samples clipped and the flash revision stayed fixed.

Two clean builds yielded the same 612,218-byte package. The application uses 359,764 of 581,564 bytes, RAM code 2,924 of 24,576, data and BSS 58,752 of 98,304 and the pool 157,664 of 344,064. This adds 3,856 application bytes and 64 data bytes over RC2. Runtime stack peaks remain unmeasured.

### Compatibility with PR #27

- Both RC2 modes produced saves on the emulator. RC3 loaded each edited pattern, left both sectors unchanged on cancellation and kept the previous slot and CITY BACKUP intact after Save All. RC2 reopened the resulting MGR7 edits in both cases. The 0.8.2 trial also recovered from a missing commit word and a corrupt payload. USB restore and the saved-state snapshot were tested in software.
- All eight quick suites and the host suite passed. The fixed-load tour of 19 banks × four scenes matched the same normal and guarded PCM fingerprints as RC2. The new [controls and MAP labels](screens.md#development-controls--085-rc3) were tested on both skins.
- The [baseline comparison](build.md#run-the-tests) captured 352,768 stereo frames per take with adaptive processing. PLAY at 60 MHz and six layers at 100 MHz matched RC2 sample for sample. The other two captures differed. The RMS change was +0.0214 dB for PLAY at 100 MHz and +0.0064 dB for six layers at 60 MHz. No capture clipped. These level measurements alone cannot establish audible equivalence.
- The embedded renderer matched the rebuilt WebAssembly module. The MGR6 regression test matched PCM and note events in all 19 banks against the public 0.8.2 engine. All 28 WAV and six MIDI files matched the RC2 exports byte for byte. Chromium 156 and Firefox 153 passed offline editing, mock SysEx, pattern audition, export and the narrow layout.

### Browser playback in the cloud

In the separate headless emulator test at 100 MHz, each run delivered 1,378 blocks with zero firmware overruns, short buffers or internal starvation. Browser throughput varied. Chromium 156 ran at 2.32× real time with zero estimated queue gaps. Firefox 153 ran at 0.21× with 2,053 estimated gaps and 0.21× with 2,133 estimated gaps when requesting the optimizing compiler. The queue simulation excludes the audio device. Use Chromium for real-time emulator playback on this host. Retest on the original Firefox configuration and the FM-1.

## 0.8.5-rc2 device candidate

[Package and first listening test](../downloads/v0.8.5-rc2/README.md) · [Development log](progress.md)

SHA-256 `821c4308043a1e8d3b8e01d44cd9eefdcd59009bee2844c7f214a716cf2d18be`. The package contains 612,218 bytes. Physical validation is pending. The smallest 60 MHz margin rose from 10.08% on RC1 to 20.53% on RC2. At 100 MHz the minimum fell from 39.91% to 35.20%. Both clocks met the 20% goal on this matrix.

### Candidate timing and memory

A clean JieLi build matched the GitHub Raw firmware. All eight quick checks, the host suite and 20 emulator jobs passed. The 14 timed workloads covered **60,661 blocks with zero late blocks**. Studio and City validate all 56 controls before timing. The City test runs both cycles at 16 bars for 32 seconds.

| Workload | 60 MHz peak | Margin | Blocks | 100 MHz peak | Margin | Blocks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Dry | 3,688.67 µs | 36.43% | 6,207 | 3,558.21 µs | 38.68% | 6,208 |
| EQ | 3,792.12 µs | 34.65% | 6,205 | 3,630.96 µs | 37.43% | 6,208 |
| Roll | 4,083.88 µs | 29.62% | 1,378 | 3,519.92 µs | 39.34% | 1,378 |
| Stress | 4,611.58 µs | 20.53% | 6,891 | 3,760.25 µs | 35.20% | 6,891 |
| Lab | 4,375.33 µs | 24.60% | 2,068 | 2,979.96 µs | 48.65% | 2,067 |
| Studio | 4,587.42 µs | 20.94% | 2,067 | 3,498.88 µs | 39.70% | 2,068 |
| City 16 | 4,598.25 µs | 20.76% | 5,512 | 3,079.21 µs | 46.93% | 5,513 |

Stress was the slowest workload at both clocks. At 60 MHz it took 606.29 µs less than RC1. At 100 MHz it took 340.04 µs more. Load protection adapts to the execution time. Fixed-mode PCM checks alone cannot predict when the device will change modes. Record the quality indicator during the [FM-1 trial](hardware.md#085-rc2-trial).

The application uses 355,908 of 581,564 bytes, RAM code 2,924 of 24,576, data and BSS 58,688 of 98,304 and the pool 157,664 of 344,064. The linker report does not measure the stack high-water mark.

### Candidate saves and arrangements

- The host tour matched RC1 across 19 city banks, four drum scenes and six layers. The PCM fingerprints were `ac5df08c` at normal load and `ff72fd1a` with forced protection. All 28 offline WAV files were byte-identical to the RC1 renders.
- The new storage tests change to PROJECT while a CITIES autosave is writing, verify that the conversion stays pending, then inject failed reads after committing the main and backup records. Each affected pair stops accepting writes until a fresh boot scan.
- The LCD tour checks the audio test, read-only details, return with SEL and canceling a project save without touching flash in both skins.

- A regression test checks that saving one city after a reset cannot lift the pending project conversion guard. The host suite covered corrupt newer city backups in both slot orders, committed deletions, unavailable flash, an eight-city MGR7 USB round trip with 64 edits, and restoration of the MGR6 image. The project codecs agreed on PHR3 and rejected incorrectly labelled records.
- The 19 one-bar MGR6 reference mixes, note events and gate endings matched the published 0.8.2 renderer byte for byte. With both City 4 cycles enabled, 16 recipes × 4 scenes produced 64 distinct Bass onset lists and 64 distinct Lead onset lists at 132 beats per minute with zero swing. This measures timing diversity. Listening remains a device check.
- Twelve four-bar full mixes compare Groove and Tension in Babilônia and São Paulo with either bank alone or both. Each pair was matched to within 0.001 dB RMS. Reproduce them with the [listening commands](build.md#candidate-listening-checks).
- All 28 measured WAV files stayed within the sample range. City 16 measured −12.25 LUFS and −0.20 dBTP. The separate processed master test measured −13.18 LUFS and −1.32 dBTP. Each colour control changed its solo waveform while keeping note events intact.
- The hardware output remains stereo at 44.1 kHz. Offline synthetic saturation trials at 11.025, 22.05 and 44.1 kHz measured nonharmonic energy at −13.31, −24.00 and −54.99 dBc. A 750 ms mono delay alone needs about 16.5, 33.1 and 66.2 kB respectively. The instrument retains the 11.025 kHz mixer and selective oversampling. These synthetic trials do not establish on-device headroom for a faster mixer.

### Candidate browser results

The standalone editor passed offline rendering, MIDI, matched playback and the 375-pixel layout in Chromium 156 and Firefox 162. The separate headless emulator test used Linux x86-64, 100 MHz, 44.1 kHz, 128-frame requests and 1,024 frames of buffering. Each pass rendered 1,378 firmware blocks with zero late blocks, short renders or internal starvation. The queue estimates use elapsed render times and exclude the operating system audio device.

| Run | Browser | Speed | 99th percentile request | Estimated queue gaps |
| --- | --- | ---: | ---: | ---: |
| First pass | Chromium 156 | 1.99× | 21.5 ms | 35 |
| First pass | Firefox 162 | 1.06× | 24.0 ms | 140 |
| First pass | Firefox 162 with optimizing compiler requested | 1.36× | 10.0 ms | 14 |
| Repeat | Chromium 156 | 2.15× | 4.6 ms | 4 |
| Repeat | Firefox 162 | 1.73× | 6.0 ms | 7 |
| Repeat | Firefox 162 with optimizing compiler requested | 1.56× | 7.0 ms | 0 |

Both engines rendered faster than real time on average. The first pass ran alongside the emulator suite and host tests. The repeat ran after the emulator suite finished. A few long requests can still cause estimated playback gaps. These estimates exclude the sound card, operating system callback and USB transport. Recheck playback on the originally affected setup.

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
