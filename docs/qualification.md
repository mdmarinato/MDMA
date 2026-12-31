# Software checks · MDMA 1.3.0

[Build and tests](https://github.com/mdmarinato/MDMA/actions/runs/52942355731), [CodeQL](https://github.com/mdmarinato/MDMA/actions/runs/52942355765) and [asset verification](https://github.com/mdmarinato/MDMA/actions/runs/53032017222) passed. All six original downloads matched their GitHub digests. The Python and HTML updaters reproduced the clean build byte for byte. The HTML test used Chromium at 390 and 1240 pixels with networking disabled after loading. It rejected a wrong size, an altered file and a second update. City Designer, Live Visual and the capture fallback passed the synthetic cockpit test.

[Direct stock download](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/mdma-1.3.0.fwsc) · [Complete manifest](../downloads/v1.3.0/SHA256SUMS-STOCK.txt) · [Source build](../tools/stock-1.3.0/NOTICES.md#rebuild-and-install)

The complete image matches the 612,252-byte [stock digest](../firmware/release.sha256). The [stock publishing job](https://github.com/mdmarinato/MDMA/actions/runs/53041281311) verified a clean build before attaching the additional files. All 11 public assets downloaded without authentication from both the versioned and latest URLs. Rebuilding from the downloaded source kit produced the same bytes. FM-1 Emu loaded the image and the mode test exercised 17 menus with save checks. These results do not validate physical hardware. USB data, RF and MIDI timing still require the device. Native radio and separate MIDI profiles remain experimental.

# Software checks · MDMA 1.2.9

Two separate Linux builds produced the same [FM-1 package](../downloads/v1.2.9/README.md). Both Hub downloads matched their published hashes. Physical validation remains pending.

# Software checks · MDMA 1.2.8

Two separate Linux checkouts of `e0422ecc4fd26bd81beb658161ff7e27cd14d3ce` built the same [1.2.8 firmware](../downloads/v1.2.8/README.md). The host suite, 28 quick checks and a rebuild against the [manifest](../downloads/v1.2.8/SHA256SUMS-ALL.txt) passed. Physical testing remains open.

# Software checks · MDMA 1.2.7

[1.2.7 package and verification](../downloads/v1.2.7/README.md) · [Device checklist](hardware.md).

`mdma-1.2.7.fwsc` · SHA-256 `96d9b2450fca61cb03d1029b070aad6d214cce01b04ac84362307dea00d70411`

Two fresh builds from source `0c981d36ea93428c9f648e9b32c6e61d9bd7ca32` using the pinned compiler, SDK and dependencies produced byte-identical 612,252-byte packages. Static budgets: application 515,776/581,564 bytes; RAM code and loop buffer 23,856/24,576; data and BSS 96,584/98,304; pool 298,436/344,064. These do not measure dynamic stack use.

The host regressions in PR #59 and #60 cover city selection during background autosave, 54 combinations of stage layer/page/city scenarios, manual-save blocking and preserved session transport. The standalone FM-1 Emu check reproduced the OP11 OFF failure on the 1.2.6 published image; the 1.2.7 image passed all six individual-layer reactivation and recall cycles. A separate eight-city run started with OP11 ON, generated five distinct cities, verified the intentional quiet city-change behavior, re-enabled the mix, muted it, started only Lead and verified OP11 recall. The exact FWSC additionally passed the 24-job timed-LCD emulator bench (63,423 blocks, zero late; minimum 16.98% at 60 MHz and 38.57% at 100 MHz) using FM-1 Emu `59842cab93571ad73a763165e5e730c0c946f928`, Rust 1.100.1, and the full panel review. The new focused OP11 stage regression is included in the panel review. The [bench results](../downloads/v1.2.7/bench-results.json) bind the timings to the firmware and emulator hashes. No physical FM-1 result for 1.2.7 is claimed.

## Earlier software checks · MDMA 1.2.6

[1.2.6 package and verification](../downloads/v1.2.6/README.md) · [Device checklist](hardware.md) · [Single-visit bench plan](revisao-2/bancada-unica.md).

`mdma-1.2.6.fwsc` · SHA-256 `c96a164cd360eb19b53cb43998e5af27575e5e74f105bde906297d3773635051`

The 612,252-byte package was rebuilt byte-for-byte. The timed-LCD emulator suite passed 24/24 with zero late blocks across 63,422 timed blocks. Minimum headroom was 16.56% at 60 MHz and 38.57% at 100 MHz. The dedicated panel checks passed, including clock-loss recovery and backing up during playback. The PLAY and six-synth-lane comparison against 1.2.6-rc1 matched all 1,540,096 stereo frames across the two clocks. These results apply to the pinned emulator and those workloads, not the physical DAC, eight-layer load or external routes.

The operator reported successful smoke testing on a physical FM-1 with 1.2.6-rc1; a case-by-case hardware log was not supplied. No new physical result for the numbered package is claimed.

[USB MIDI qualification](rc/qualification-midi.md) · [City and storage qualification](rc/qualification-city-storage.md) · [Stability baseline](rc/qualification-baseline.md) · [Host-only FFT experiment](rc/scope-fft-experiment.md).

## Earlier software checks · MDMA 1.2.5

[1.2.5 firmware and verification](../downloads/v1.2.5/README.md) · [Device checklist](hardware.md).

The new host regressions cover OP11 across focus and editors, partial rhythm transport, all eight MIX.MENU entries and meters, layer browsing without playback-mode changes, and save roundtrips with independent city tempo settings. External-clock and internal downbeats are checked separately. No new physical FM-1 test is claimed.

## Earlier results · MDMA 1.2.3

[Installation](install.md) · [Release manifest](../firmware/release.sha256) · [Build instructions](build.md) · [Device checklist](hardware.md)

[1.2.3 firmware and checks](../downloads/v1.2.3/README.md). The operator approved release. All 27 quick tests passed, including CHOP and LOOP gate release. The expanded control test also passed with held keys. No separate 1.2.3 emulator run or itemized hardware log is claimed.

## Earlier results · MDMA 1.2.0

[1.2.0 image and test details](rc/1.2.0-layer-unification.md). The firmware passed 27 quick tests and 17 focused panel scenarios in software. Physical validation of this release remains open.

## Earlier results · MDMA 1.0.0

`mdma-1.0.0.fwsc` · SHA-256 `905905979f85efb011b5a5a7af06a7c058af980ff7bd9d2470228353bb62a2e6`

The release build identifies itself as `FM-1_63770001` and occupies 612,252 bytes in the package. The linker reports 508,012 of 581,564 application bytes, 23,856 of 24,576 RAM code and loop bytes, 96,248 of 98,304 data and BSS bytes and 298,436 of 344,064 pool bytes. These figures exclude physical stack measurements.

Use the matching image for each result. Rebuild with `make verify`. With FM-1 Emu configured, run `make panel` and `make bench`. Keep the timing logs and memory report with the hash. Run `make rc-host` for the optional host tools. The [RC9 measurements](rc/1.0.0-rc9.md) apply to that candidate only.

Physical validation of 1.0.0 remains open. Check replacement takes and recovery, display and Reader, USB audio and MIDI, Bluetooth, Radio and long sessions on a backed-up unit. The [LINK bridge](rc/deck-link.md) needs separate tests with each destination.

## Release comparison

The direct baseline is [1.0.0-rc9 at 88b6b03](https://github.com/mdmarinato/MDMA/tree/88b6b031500915bc725fa4f3256e365faf8118e5), SHA-256 `f026491741e9dd9909a07fa2225fcacc2adc252083c2b7883ad0cad1d320b6f4`. The release has its own updater identity and links to its matching companions.

| FM-1 Emu | PLAY | Six layers |
| --- | --- | --- |
| 60 MHz | 363,520 stereo frames identical | 406,528 identical |
| 100 MHz | 363,520 stereo frames identical | 406,528 identical |

These are raw PCM comparisons from PLAY before gain matching. Reproduce using `node firmware/tests/compare-audio.mjs "$EMU_DIR" "$RC9" build/mdma-1.0.0.fwsc build/vs-rc9 exact 100` and repeat with 60. The [RC9 record](rc/1.0.0-rc9.md) explains the earlier SIX divergence at 100 MHz against RC5 and RC8. A separate read-only trace is available with `MDMA_TRACE_GUARD=1` and both matching symbol directories.

## Archived 0.9.9 Beta · maintainer approval

Historical FM-1 emulator captures from 0.9.9 Beta: [LIST · SAMPLE](screens/beta-099-list.png) · [MAP · VOCAL](screens/beta-099-map.png) · [MIXER](screens/beta-099-mixer.png) · [Beta capture workflow](https://github.com/mdmarinato/MDMA/actions/runs/50893774750).

The [manifest](../firmware/history/preview.sha256) identifies `73f0a8ca62c257fe4d45bc111c621584ab7d1989ec1dd95abfd8a8b200bbff55`. Reproduce with the PR #38 FM-1 preview build. Check the matching run and its evidence before using measurements. The [RC1 audit](ux/Auditoria-099.md) covers the [frozen package](../downloads/v0.9.9-rc1/README.md). Use the [device checklist](hardware.md) and the eight-layer tour in the [user protocol](ux/Protocolo-UX.md) on this new build. The maintainer has approved 0.9.9 Beta.

## Historical results for the previous image only

`mdma-0.9.9.fwsc` · 612,252 bytes · SHA-256 `328557d6a94feaf5047cf0439b01a0e2502e8b927787da1a86c321e69348e508`

The [earlier checkpoint](review-0.9.9-ne.md) was reproduced before updating the Hub. Its digest and hardware observations do not qualify this build. Use the [device checklist](hardware.md) on the new image.

Two independent builds produced identical firmware and memory reports. All 20 quick suites and the full host suite passed. The layout test checked 9,809 panel and Help frames across three skins with no detected text overlap or overflow. The Chromium Hub test and flash ownership and recovery checks passed.

The emulator checked the eight fixed LIST rows on Prisma, Classic and Fractal, plus all 19 Global rows and their Help return paths. The [native menu tour](screens.md) entered all nine Advanced sections and seven Tools sections, opened contextual Help, released GLO back to the same page and returned to the instrument. The five save pairs stayed unchanged. Separate emulator tests covered Sample → Radio, Vocal BEAT, LIVE MASTER FX, per-city Sound, SAVE during Vocal LOOP, display persistence, Factory Reset and refusal to erase an unowned sector. The emulator used the hosted FM-1 Emu web build. It does not validate live RF, USB host behavior or charging.

The image uses 494,780 of 581,564 application bytes, 23,856 of 24,576 bytes for RAM code and loop buffer, 95,704 of 98,304 bytes for data and BSS, and 338,372 of 344,064 pool bytes. These are linker figures. Measure stack use, timing and audio stability separately on the device.

## Public test archive · MDMA 0.9.6

[Test guide](../downloads/v0.9.6/README.md) · [Memory report](../downloads/v0.9.6/memory.json) · [Device checklist](hardware.md)

`mdma-0.9.6.fwsc` · 612,252 bytes · SHA-256 `ecaa6ef13ac8a30b6bee732f5a35057b11112d40c9c9f7741a9b049195121531`

- Two clean builds produced byte-identical firmware and memory reports. All 20 quick suites and the full host suite passed. The host layout review exercised 9,603 panel and Help frames with zero detected text collisions or out-of-bounds runs. Skin switching preserved navigation, serialized city data and PCM samples. The palette check covered 19 accents per skin.
- The timed FM-1 emulator exercised the default voice, text editing, audition, a display preference write, a silent reboot from the same two sectors, one minute of idle time, a moving logo, the first GLO press and a moving step strip in LIST and GLO. All 13 Advanced sections returned correctly and five instrument save pairs stayed unchanged.
- The embedded Hub passed an offline Chromium check on desktop and mobile layouts. The test uses simulated responses. The AC791N linker reports 473,556 bytes of application code, 94,992 of 98,304 bytes of data and BSS, and 342,964 of 344,064 pool bytes.
- The voice test checks silence, bounds, stop, loop, word timing and maximum text expansion. A separate interrupted-write test preserves the previous preference and payload. Neither check measures the analogue output.
- This is a focused test pass. The historical timing results below apply to their own firmware versions. Live radio, Bluetooth, phones, boot clicks, long sessions and actual audio deadlines remain physical checks.

Reproduce the focused panel test after building with `MDMA_DISPLAY_SMOKE=1 node firmware/tests/test-lcd.mjs "$EMU_DIR" build/mdma-0.9.6.fwsc`. For section navigation run `node firmware/tests/test-modes.mjs "$EMU_DIR" build/mdma-0.9.6.fwsc`.

## Archived software checks · MDMA 0.9.2

[Download and credits](../downloads/v0.9.2/README.md) · [Memory report](../downloads/v0.9.2/memory.json) · [Reproduce](build.md) · [Hardware checklist](hardware.md)

Three Linux builds produced identical firmware and memory reports. The 612,252-byte firmware has SHA-256 `9f749ac03afc115006ee7ce94f765d305366e207adaec0a1054b562a09670289`. Code uses 489,832 of 581,564 bytes, static data uses 83,360 of 98,304 bytes and the pool has 20,300 bytes free.

- All 16 quick tests passed. The host display test covered 3,000 panel and help frames with no text collisions or out-of-bounds runs. The in-memory Radio receiver handled 2,048 stereo blocks. Advanced settings recovered interrupted writes.
- City Designer passed mock MIDI backup, migration, editing, export and mobile layout tests in Chromium 156 and Firefox 153.
- The offline Radio browser test covered pairing, search, unavailable streams, stereo PCM, stop and responsive layout.
- [Native captures](screens.md) show both skins at 240 × 240. A complete physical check of this exact firmware remains unconfirmed. Wireless stability, USB audio and speech still require device testing.

### Archived 0.9.2 audio timing

[FM-1 Emu](https://github.com/joakimeriksson/fm1-emu/commit/59842cab93571ad73a763165e5e730c0c946f928) exercised both skins, Advanced navigation, migration and playback. The table measures the emulated instrument. Test radio reception, Bluetooth and USB on the physical FM-1.

`mdma-0.9.2.fwsc` · SHA-256 `9f749ac03afc115006ee7ce94f765d305366e207adaec0a1054b562a09670289`

| Workload | 60 MHz peak | Margin | Blocks | 100 MHz peak | Margin | Blocks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Dry | 3,912.46 µs | 32.57% | 6,206 | 3,551.29 µs | 38.80% | 6,208 |
| EQ | 4,001.75 µs | 31.04% | 6,206 | 3,590.04 µs | 38.13% | 6,208 |
| Roll | 4,322.71 µs | 25.50% | 1,379 | 3,068.04 µs | 47.13% | 1,378 |
| Stress | 4,864.92 µs | 16.16% | 6,891 | 3,863.12 µs | 33.43% | 6,891 |
| Lab | 4,755.46 µs | 18.05% | 2,068 | 3,258.17 µs | 43.85% | 2,067 |
| Studio | 4,870.58 µs | 16.06% | 2,067 | 3,426.50 µs | 40.95% | 2,068 |
| City 16 | 4,893.71 µs | 15.66% | 5,512 | 3,244.83 µs | 44.08% | 5,513 |
| Live | 3,998.12 µs | 31.10% | 1,380 | 3,236.33 µs | 44.23% | 1,380 |

23 emulator jobs passed with zero late blocks in 63,422 timed blocks.
Minimum margin at 60 MHz was 15.66%.
Minimum margin at 100 MHz was 33.43%.

## Archived MDMA 0.8.6-rc11

[Download and test plan](../downloads/v0.8.6-rc11/README.md) · [Memory report](../downloads/v0.8.6-rc11/memory.json) · [Device checklist](hardware.md)

SHA-256 `d4b03c093a237a65b480e20ba3b2aec3d3c9d690744cdcc355148f7f1d569102`. The package is 612,252 bytes. Application code uses 489,836 of 581,564 bytes. Static data uses 83,360 of 98,304 bytes.

## RC11 checks

- All 16 quick tests passed, including 3,000 display and help frames and full Reader names for both pages.
- Compared the Envelope and Advanced screens pixel by pixel against RC10 in FM-1 Emu. Only the shortened titles changed in Prisma and Classic. Verify both headings on the device before release.

## Archived MDMA 0.8.6-rc10

[Package](../downloads/v0.8.6-rc10/README.md) · [Memory report](../downloads/v0.8.6-rc10/memory.json)

SHA-256 `40acdc819b98945345283974983a46ad22d0aa841fe1e199872f2b2e1bd7e71f`. The package is 612,252 bytes. Application code uses 489,752 of 581,564 bytes. Static data uses 83,360 of 98,304 bytes.

## RC10 checks

- Two fresh builds produced identical firmware and memory reports. FM-1 Emu opened all ten Advanced sections and returned without changing any of the five save pairs. Screenshots confirmed the short BT and USB titles and full labels in the cards.

- All 16 quick checks passed. The display test checked 3,000 panel and help frames across both skins, including Prisma glyph bounds and the transport indicator. The Bluetooth test verified the 60-second pairing timeout and return to READY. Reader v1 and Big Screen v2 passed the host protocol tests.
- The owner reported good operation on RC9 and supplied photos of crowded titles. Verify the shorter headers and Reader on a physical FM-1. The full audio timing report below applies only to RC9.

## Archived MDMA 0.8.6-rc9

[Package](../downloads/v0.8.6-rc9/README.md) · [Memory report](../downloads/v0.8.6-rc9/memory.json)

SHA-256 `14661de9ab85c5f7ad78a69fec8025b73bdd9b9d02693f72961b10f88fa1a940`. The package is 612,252 bytes. Application code uses 489,852 of 581,564 bytes. Static data uses 83,360 of 98,304 bytes. The pool has 20,300 bytes left at link time.

## RC9 checks

- Two clean builds produced byte-identical firmware and memory reports. The package and editor match their pinned commit.
- All 16 quick tests and the full host suite passed. The panel test checked 3,000 frames without text collisions or out-of-bounds runs. The in-memory HTTP receiver handled 2,048 stereo blocks, limits and teardown.
- [FM-1 Emu](https://github.com/joakimeriksson/fm1-emu/commit/59842cab93571ad73a763165e5e730c0c946f928) exercised both skins, all ten Advanced sections, save preservation, migration and audio workloads. The timing results below measure emulated playback. Test wireless load separately on hardware.
- The embedded page passed Chromium tests at 320 and 750 pixels. The tests cover the splash caption, the three presets in hardware order, login, help, alternate station names, duplicate URLs, failed streams, stereo PCM from a generated WAV and stop.
- The owner reported that only Full Radio failed on the previous build. RC9 removes that preset and footer link. This feedback does not establish endurance or the cause of the RC5 and RC7 resets. Repeat the [device tests](hardware.md) on RC9 before release.

### RC9 audio timing

| Workload | 60 MHz peak | Margin | Blocks | 100 MHz peak | Margin | Blocks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Dry | 3,912.46 µs | 32.57% | 6,205 | 3,551.29 µs | 38.80% | 6,208 |
| EQ | 4,013.17 µs | 30.84% | 6,206 | 3,590.04 µs | 38.13% | 6,208 |
| Roll | 4,153.58 µs | 28.42% | 1,379 | 3,068.04 µs | 47.13% | 1,378 |
| Stress | 4,865.04 µs | 16.16% | 6,891 | 3,863.12 µs | 33.43% | 6,891 |
| Lab | 4,693.79 µs | 19.11% | 2,068 | 3,261.21 µs | 43.80% | 2,067 |
| Studio | 4,860.04 µs | 16.24% | 2,067 | 3,426.50 µs | 40.95% | 2,068 |
| City 16 | 4,893.42 µs | 15.67% | 5,512 | 3,244.83 µs | 44.08% | 5,513 |
| Live | 3,998.12 µs | 31.10% | 1,380 | 3,236.33 µs | 44.23% | 1,380 |

23 emulator jobs passed with zero late blocks in 63,421 timed blocks.
Minimum margin at 60 MHz was 15.67%.
Minimum margin at 100 MHz was 33.43%.

## Archived MDMA 0.8.6-rc8

[Package](../downloads/v0.8.6-rc8/README.md) · [Memory report](../downloads/v0.8.6-rc8/memory.json)

SHA-256 `c351ae6dd8fc06426ebff45712121b21c71c6f388c4d29e9f67b8f17b0419736`. The 612,252-byte package matched a second build and the pinned download. Application 489,792 of 581,564 bytes. Static data 83,360 of 98,304 bytes. The pool has 20,300 bytes left at link time. Audio timing under wireless load still needs a physical measurement.

## RC7 fault and RC8 change

FIP played briefly and Nightride failed near startup on the owner's FM-1. The RC7 photos show vector 1, RETI `00000470`, RETS `020148E8`, DEBUG `00080000`, stack `01C7BFFC` and trace `0000046F 020138A0 02013898 020138A0`. The matching RC7 rebuild places the timer interrupt at `0200046E`. RETI is outside the application. Its low bits match a location in that interrupt. The trace includes rectangle drawing. This is insufficient to identify the cause.

Following the [FM-1 radio reports and board support code](fm1-ecosystem.md), RC8 ramps VDC14 to level 7 and SYSVDD to level 15 in that order when starting Wi-Fi or Bluetooth. These are the documented V15 settings. The firmware checks register readback up to three times and leaves wireless off on failure. This checks configuration only. It cannot measure the actual voltage. RC8 also skips periodic full redraws on unchanged Wi-Fi and Radio pages. Repeat playback on the physical unit before release.

## RC8 checks

- All 16 quick checks and the full host suite passed. The display test checked 3,000 panel and help frames with no text collisions or out-of-bounds runs. Wireless startup tests cover successful and failed readback. The in-memory HTTP test handled 2,048 stereo blocks, queue limits and teardown.
- FM-1 Emu passed the timed display tests, including LED states, both skins and GLO behavior. All ten Advanced sections opened and returned with the five save pairs unchanged. Physical LED brightness still needs review.
- The offline Chromium test covered pairing, the source link, eight help topics, keyboard and touch input and unavailable audio. In a separate live check, Chromium delivered 886 audio blocks across a WAV, Nightride, FIP and FIP Electro through the host-built receiver and mixer. Device source changes and stop worked. This test used a simulated network link to the receiver.
- The published Full Radio stream redirected to HTML. RC8 retained a browser-only retry until RC9. Check the provider again before restoring a hardware preset.

## Archived MDMA 0.8.6-rc7

[Hardware test](../downloads/v0.8.6-rc7/README.md) · [Memory report](../downloads/v0.8.6-rc7/memory.json)

SHA-256 `b2ede5980db7d19e04aacbc540e782e74c616d3a9439907ab77ae24fd66673fa`. Application 486,852 of 581,564 bytes. Static data 83,344 of 98,304 bytes. The buffer pool uses 323,764 of 344,064 bytes, leaving 20,300 bytes. This is a linker measurement. It does not establish runtime audio headroom.

### RC5 Radio crash report

The owner opened the page and heard the first seconds of audio on RC5. The device reported vector `00000001`, RETI `00000470` and RETS `02011DD2`. A byte-identical RC5 rebuild shows RETI outside the application and RETS inside a multiword instruction. These values do not identify the failing call. The browser timeout follows a lost device connection. The original cause remains unconfirmed.

RC7 defers TCP processing until the station receive pass returns, bounds the queue to six packets and keeps the transmit staging array off the stack. It validates datagram lengths and defers automatic writes while receiving audio. The crash display now shows the vector, return registers, EMU, DEBUG, stack and four trace words. If a fault recurs, collect the display and exact build hash. No network identifiers or passwords are required.

### RC7 verification

- The host suite exercises browser requests over an in-memory IPv4 link, 2,048 stereo blocks, malformed lengths, queue saturation, expiry and shutdown. A separate mixer test covers overrun, underflow, counter wraparound and repeated restarts.
- Chromium sent a WAV and live Nightride and FIP audio to a local test receiver. Search, wrong code, stop, theme changes and small viewports were checked. The browser tests and the TCP test use distinct receivers. Neither reproduces the physical RF path.
- Verify the crash and the RC2 keyboard and MIDI Learn reports on a backed-up FM-1. Check real USB, timing and [accessibility](accessibility.md) before release. See the [device checklist](hardware.md).

## Archived MDMA 0.8.6-rc5

[Native build](../downloads/v0.8.6-rc5/README.md) · [Memory report](../downloads/v0.8.6-rc5/memory.json)

SHA-256 `4950277ca6a6d22661f06ea7eee06902158e9ff9d816993ce754bdb4299f1ea9`. The application uses 479,164 of 581,564 bytes. Static data uses 80,816 of 98,304 bytes and the pool uses 298,648 of 344,064 bytes.

- Two independent builds produced the same SHA-256. The complete host suite and all 15 offline checks passed. The display tour covered 2,926 panel and help frames with no text collisions. FM-1 Emu opened and closed all ten sections with all five save pairs unchanged.
- The TCP test serves the actual page over an in-memory IPv4 link. It checks the code, partial requests, station selection, 20 stereo blocks, oversized input rejection, timeout and teardown.
- A Chromium test with a local HTTP test receiver sent a WAV, Nightride and FIP and responded to a stop command. The directory returned results. The Full Radio stream redirected to a web page. Availability can change.
- On RC2 the owner reported restarts on MIDI Learn and during Wi-Fi keyboard entry. The cause remains unconfirmed. Host checks do not emulate RF traffic, screen electronics, USB host behavior or audio deadlines on the physical unit. Follow the [device checklist](hardware.md).

## Archived MDMA 0.8.6-rc1

[Candidate](../downloads/v0.8.6-rc1/README.md) · [Reproduce the checks](build.md) · [Release review](release-review.md) · [0.8.5 results](https://github.com/mdmarinato/MDMA/blob/v0.8.5/docs/qualification.md)

These results belong to the pinned RC1 binary. Rebuild and rerun the tests for the unified source before making timing, compatibility or reliability claims.

## Coverage

- Three builds matched the pinned SHA-256, including the independent verification build. All ten quick checks and the full host suite passed. The emulated round trips returned to the instrument from all eight destinations and preserved the five instrument save pairs byte for byte on the test image.
- The capture run produced 125 views per instrument skin and a separate set of prompt, help and landing screens for all eight Advanced entries. CI also runs the storage harness directly against the patched platform without the firmware toolchains.

- Test firmware SHA-256 `fbca4866dcd9b34dfd4728d3b436a724521d2b1dd1616b86cc69ebb91e2c6234`. The MDMA application occupies 498,256 of 581,564 bytes. The 612,218-byte installer has separate packaging overhead.
- The router uses 394,816 of 491,264 bytes of application SRAM. The Wi-Fi runtime uses 179,948 of 475,136 bytes. The two additional images and instrument never run concurrently. A warm restart checks the one-use request and the decompressed image CRC before transferring control.
- The panel harness renders 2,508 combinations of layer, skin, page, confirmation and help. It checks instrument text bounds and collisions. Emulated display captures cover the actual pages, including the additional router and wireless destinations.
- The Advanced storage test checks both the 256-byte page buffer and full-record writer. A failing read or foreign sector stops the write. Tests interrupt before the ownership stamp, payload and final header, then retry and load. The independent router fixture also interrupts a 522-byte preset bank page by page.
- The patched router UI suite passed with simulated inputs and audio. Its flash fixture recovered the earlier preset bank after each interruption, allowed a retry and fell back to the earlier slot after payload corruption.
- The Wi-Fi host harness uses test doubles for the radio, LCD and network. It checks password masking, wrong input length, joining, forgetting, rejected writes, unavailable ports, malformed packets, sender isolation, stereo output, overflow and silence on underrun.
- Chromium and Firefox passed the City Designer tests with simulated SysEx, backup and migration, MIDI, six stems and mobile layout. A real device and cable remain necessary.

## Audio timing

The measurements below describe the normal instrument in FM-1 Emu. They are separate from wireless codec latency and USB round-trip time.

`mdma-0.8.6-rc1.fwsc` · SHA-256 `fbca4866dcd9b34dfd4728d3b436a724521d2b1dd1616b86cc69ebb91e2c6234`

| Workload | 60 MHz peak | Margin | Blocks | 100 MHz peak | Margin | Blocks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Dry | 3,790.29 µs | 34.68% | 6,206 | 3,559.46 µs | 38.66% | 6,207 |
| EQ | 3,838.29 µs | 33.85% | 6,207 | 3,591.67 µs | 38.10% | 6,208 |
| Roll | 4,116.04 µs | 29.07% | 1,378 | 2,946.38 µs | 49.22% | 1,378 |
| Stress | 4,646.04 µs | 19.93% | 6,891 | 3,767.71 µs | 35.07% | 6,891 |
| Lab | 4,477.75 µs | 22.83% | 2,068 | 2,990.29 µs | 48.47% | 2,067 |
| Studio | 4,611.92 µs | 20.52% | 2,067 | 3,910.79 µs | 32.60% | 2,068 |
| City 16 | 4,615.75 µs | 20.45% | 5,512 | 3,336.25 µs | 42.50% | 5,513 |
| Live | 4,083.04 µs | 29.64% | 1,380 | 3,495.92 µs | 39.75% | 1,380 |

23 emulator jobs passed with zero late blocks in 63,421 timed blocks.
Minimum margin at 60 MHz was 19.93%.
Minimum margin at 100 MHz was 32.60%.
