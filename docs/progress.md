# MDMA development log

[Roadmap](roadmap.md) · [Build](build.md) · [Published 0.8.2](../downloads/v0.8.2/README.md)

The work started at `8d36e8e`. The internal 0.9.0 release candidates below led to the numbered 0.8.2 release.

## Resume

[0.8.5-rc4 test package](../downloads/v0.8.5-rc4/README.md) · [PR #27](https://github.com/mdmarinato/MDMA/pull/27) · [Controls](controls.md)
Test the current firmware on the FM-1 with both skins. Check held keys, manual scenes, takes, conversion, rollback and sustained playback. Keep 0.8.5 open and 0.8.2 published.
Run make quick for edits, make verify for host and build, make emulator with EMU_DIR for full checks and make report for the timing table.
Read docs/production.md for controls and rollback, docs/qualification.md for results and docs/roadmap.md for priorities.

## 1. Flash integrity and regression tests

Commit `eba49ee` aborts before erase on a failed read of either copy. The ownership check also requires the target sequence to match. The boot path no longer scans all ten slots twice to derive a global sequence. CRC32 uses a 64-byte nibble table. The host and firmware builds reject implicit function declarations.

The new [storage suite](../firmware/tests/test-storage.c) and the existing integration suite passed with ASan and UBSan. Five save kinds × three generation layouts covered 455 injected read failures, 15 interrupted erases, 285 save boundaries and 1,020 failed or partial page and commit writes. A synthetic 0.6.2 orphan record allowed export of the older set with writes blocked. An original affected device image remains unavailable. These are simulated faults.

## 2. Timing units and panel structure

Split MAP, SEQ, city management and pattern editing into screen-specific modules. Named DAC and mixer rates keep the 27 Hz DC corner and twelve-second tail timer explicit. The first guard trial built with JieLi and measured zero late blocks in stress and Lab at 60 MHz and EQ at 100 MHz. Minimum margins of 3.42%, 3.99% and 31.66% respectively still require work at 60 MHz.

## 3. Arrangement and performance controls

New cities choose deterministic per-layer variations. Existing sets keep their stored choices. Added Euclidean drum drafts, six undo levels with redo, scene energy, strip morphs, per-lane swing, independent sample and hold, adjustable ducking and five XY paths. Studio and Live are accessible from Tools. The first Lab and panel sanitizer runs passed after updating the guard threshold test. Sound banks and project persistence are still in development.

## 4. Save format and load guard

A guard trial gave 12.39% stress and 11.76% Lab margin at 60 MHz and at least 38.47% EQ margin at 100 MHz. The guard lengthens the mixer control interval under load and fades the room out in 64 mixer ticks. Run the complete matrix again on the final binary.

The opt-in MGR7 record keeps the 4,072-byte sector payload. SYSTEM K2 clockwise arms project mode and pauses autosave until an explicit full save. Legacy K1 behavior stays available. Eight-city migration, 64 edits, boot, POINT, partial save, downgrade and malformed data passed the host project suite. Project settings belong to SAVE ALL. Keep an external MGR6 backup. Compression can refuse a dense set before writing. Never downgrade firmware with MGR7 on flash.

## 5. Audio experiments and offline renderer

The Studio sanitizer test passed with Euclidean previews, history rollover, independent S&H, the 88-frame limiter impulse, all five paths and extreme settings. Added opt-in strip colors, master conditioning, TPT and ladder bass alternatives, four-line feedback delay network, linked lookahead and dither. A separate freestanding build of the same C sources now renders at a fixed drum rate and collects note events without a device. The JavaScript and C project codecs agreed on all 64 records across eight cities, invalid settings and the sector size limit. Full emulator qualification is running.

## 6. City Designer and clean build checks

Integrated the compressed renderer into the standalone HTML. A fresh module runs all generators for every stem, preserving timing and deterministic note events. Chromium and Firefox produced all six one-bar stems and MIDI in headless tests. The Node harness verified the WAV headers, independent macro changes, shared events and 1/2/4/8/16-bar lengths. The first clean build exposed outdated symbol names in the memory report. UBSan then found a signed multiply overflow in the 128-frame mixer ramp. The equivalent 3525/16384 ratio fits in 32 bits. The firmware, renderer and timing matrix were rebuilt for this fix. Verify the final results before installing.

## 7. Extended loads and recovery

A twelfth workload enabled all Studio banks. The initial 60 MHz run missed 174 deadlines. The guard now keeps the requested output delay with fixed attenuation and bypasses smoothing and dither. The emergency tier retains trim and suspends Amb widening and master tone controls. The repeat measured zero late blocks with 13.02% margin at 60 MHz and 45.58% at 100 MHz. The guard is disabled for offline renders. The USB simulation exported and restored a full eight-city MGR7 project across reboot with all 64 records, active selection and untouched POINT sectors. Filter sweeps and 19 impulse tests passed. Both browsers fit a 375-pixel viewport.

## 8. Candidate qualification and handoff

Commit `9091e13` built the verified 0.9.0-rc1 firmware. The [RC1 qualification report](https://github.com/mdmarinato/MDMA/blob/5c3179c/docs/qualification.md) lists the 49,636 measured blocks, 12 workloads, host checks, Firefox throughput and offline measurements. Minimum margins were 11.20% at 60 MHz and 37.73% at 100 MHz with no late blocks. The full test guide includes [Studio and Live](production.md#studio-and-live) on both skins. The scheduled stable download check now compares the released editor with its own tag.

## 9. Optional city phrasing

The RC2 build adds Studio bank 13. Each of the 19 origins has a distinct rhythm and a six-note motif. One, two or four bars drive the Lead. Pluck can answer a gap. Explicit step edits take precedence. Zeroing all four controls omits the optional eight-byte PHR1 extension, preserving the previous MGR7 wire layout. Use RC2 to read projects with PHR1. Keep a separate MGR6 backup.

The Studio and project sanitizer suites passed along with the C and City Designer round trips, including malformed extensions. The new renderer records Lead gate ends for MIDI. Full timing measurements and the editor handoff follow in the next checkpoint.

## 10. Editor, backup validation and MIDI

The RC2 editor compares four-bar loops without replacing the set. Both headless browsers passed lead and pluck visualization, the playhead switch, six stems, MIDI and mobile layout. The MIDI tests cover exact bar boundaries and Lead releases. The C and browser decoders reject 17 additional invalid city fields and truncated extensions. The sector tests check an exact fit and a one-byte overflow.

The four-bar test rendered 16 recipes × four scenes twice. Lead onset sequences rose from 1 to 58. Bass stayed unchanged. With all phrase controls at zero, RC1 and RC2 produced identical JSON, PCM and note events on 19 one-bar MGR6 mixes and the RC1 eight-bar MGR7 demo.

## 11. RC2 verification

Commits `01cf846` and `5fa3129` contain the firmware and editor updates. The [RC2 report](https://github.com/mdmarinato/MDMA/blob/38cd2e9/docs/qualification.md) covers all 49,638 timed blocks across twelve workloads. Minimum headroom was 11.88% at 60 MHz and 37.93% at 100 MHz. No blocks missed their deadlines. The standalone editor passed both browsers. Firefox emulation was slower than real time in the headless test. The clean JieLi build matched the candidate checksum.

## 12. Bass and synth controls

RC3 adds a four-control Studio bank. The 19 Bass motifs can follow one, two or four bars. Key changes with no intervening rest can glide. A separate fundamental blend and triangle control change Bass and Lead timbre. The editor can compare either bank in isolation. Both the browser and the firmware use the PHR2 trailer only for nonzero bank 14 settings. Clearing that bank restores the prior wire format.

The sanitizer tests checked distinct rhythms, ties, glide, exact sector capacity and one-byte overflow. The C and browser codecs agreed. JSON, PCM and event comparisons against RC2 matched on 19 one-bar MGR6 mixes and the eight-bar RC2 MGR7 demo with bank 14 disabled. The first 60 MHz Studio trial fell below the 10% target. The revised triangle and control smoothing recovered headroom. Verify the actual knob positions and repeat the timing matrix before handoff.

## 13. RC3 verification and shorter test runs

The old Studio workload moved to the next bank before every encoder step had arrived. The test now checks the actual 56 values before timing starts. The LCD tour also checks banks 13 and 14 on both skins. The [RC3 report](qualification.md) replaces the previous timing table. City Designer reports compressed capacity before export, compares banks or scenes and follows each player's score. The [short edit cycle](build.md#short-edit-cycle) separates fast checks from full verification.


## 14. RC4 device candidate

Commit `2f8361a` updates drum scenes, ARP, MAP, kit mute and the two SAVE rows. The [test package](https://github.com/mdmarinato/MDMA/blob/51d475d/downloads/v0.9.0-rc4/mdma-0.9.0-rc4.fwsc) matches the pinned SHA-256. The offline editor includes the rebuilt renderer. The Lab benchmark now verifies 24 routes before playback. All 18 emulator jobs passed with zero late blocks across 49,637 timed blocks. See [measurements and browser limits](https://github.com/mdmarinato/MDMA/blob/51d475d/docs/qualification.md) and [controls](production.md#performance-controls). Physical device testing is pending.

## 15. MDMA 0.8.2

The numbered build at `2056d00` uses the stable USB identity and includes the previous candidate features. Both skins show NEXT across screens. The review closes when a queued city arrives. GLOBAL scrolls through eleven settings, with six rows above a dedicated footer. The help panels spell out the controls and the drum sequencer lists the current knob assignments.

The [release](../downloads/v0.8.2/README.md) includes the firmware, checksum and offline City Designer. The public download list retains 0.5.7 for comparison and migration. [Measurements](qualification.md) cover software tests. Hardware validation remains open.

## 16. Playback budget and recovery

The first timing pass met all 49,638 simulated deadlines. The closest workload was Studio at 60 MHz with 10.13% spare time. Synchronized routes share one tempo calculation per block. The guard can skip the intermediate drum rate on an over-budget attack, and aligned mixer ticks no longer calculate discarded drum interpolation. The recovery test covers both a drum-only reduction and full protection, including a load spike that restarts the eight-second timer. Repeat the complete timing matrix on the final image.

## 17. Browser playback diagnostics

The browser harness records request count, p99 and maximum render times and estimates gaps in a 1,024-frame queue. Run python3 firmware/tests/browser-audio.py DIST IMAGE --diagnose for a separate Firefox process requesting the optimizing WebAssembly compiler. This diagnostic leaves user preferences untouched. The simulation excludes output-device scheduling and the browser audio thread.

## 18. Main set and city backup recovery

Both backup orientations now recover a valid older city beside a newer CRC-correct record with invalid city data. The read path respects a committed deletion, blocks writes to an uncertain pair and reuses the existing wire buffer. Flash becoming unavailable clears stale backup indicators. Host checks passed for storage, projects, the panel and Studio. A real power cycle and the original affected 0.6.2 image remain untested.

## 19. City arrangements

Three factory sounds and sixteen recipes each have complementary Bass and Lead answers, percussion accents, an ambience colour and a Pluck reply. The new modes follow layer origins. Shaped steps and manual notes stay in control. Studio checks cover all banks and scenes at four, eight and sixteen bars, including independent answer rhythms, downbeats and repetition.

## 20. Scene turns, playback and project compatibility

Studio banks 13 and 14 offer City 4, 8 and 16. City changes start a call on the next bar. Scenes share the phrase clock so short chain entries still reach the answer. The PHR3 trailer is emitted only for the new cycles. The existing MGR6, PHR1 and PHR2 formats stay unchanged. Entering a City cycle in project mode pauses automatic writes until Save All. Both codecs passed round trips and malformed trailer checks. The rebuilt editor exports all three lengths and tests manual overrides. Keep a separate 0.8.2 backup.

## 21. Instrument tone and transient tests

The colour controls now use separate shelves for drum body and melodic presence. Pluck and Sparks can shorten their attacks. Sparks retain their pan, and the ambience side signal rejects low frequencies. The alternate Bass filters now follow the note envelope. Drum transients follow the difference between fast and slow levels. The host tests passed. The first 60 MHz Studio run had 8.68% spare time, below the 10% target. The peak occurred in the highest protection tier. Keep this build out of distribution.

## 22. Dynamics, stereo output and returns

Studio recovered to 11.09% margin at 60 MHz. City 16 held 11.07% at the same clock across 32 seconds. Both timed runs used all 56 verified controls. The last guard keeps a one-pole cutoff and dry blend, omits extra transient shaping and uses a slower stereo detector with compensated attack and release. Changing tempo crossfades the delay over 128 mixer ticks. A reverb change fades out and retires both networks before reopening. The optional symmetric output filter adds one frame. Host impulse tests passed for both room directions, delay, stereo compression, smoothing, three filter rates and tails on 19 banks.

## 23. Device handoff

[Draft PR #27](https://github.com/mdmarinato/MDMA/pull/27) keeps the [earlier 0.9.1-rc1 test build](https://github.com/mdmarinato/MDMA/blob/9631d0b/downloads/v0.9.1-rc1/README.md) separate from the published releases. The raw firmware from commit `a5d3007` matched the fresh JieLi build. The full emulator suite passed 20 jobs with zero late blocks across 60,660 timed blocks. Both skins passed the LCD tour. The editor passed in Chromium and Firefox. Headless Firefox emulation remained below real time. See the [original results](https://github.com/mdmarinato/MDMA/blob/9631d0b/docs/qualification.md). Keep the release unchanged until physical testing.

## 24. Live performance controls

Hold Record on MAP for 350 milliseconds to adjust motion without stopping playback. Select and Algorithm choose the horizontal and vertical destinations. Knobs 1 through 4 set path, cycles per eight beats, size and reverb. Release to see the assigned axes. Tap Record for Scope. Levels follows the audible bar through step 16 and distinguishes a full-scale layer from master limiting. The performance, panel and Studio host tests passed. The LCD tour now captures the new controls on both skins.

## 25. Consolidated 0.8.5 hardware trial

[0.8.5-rc1](https://github.com/mdmarinato/MDMA/blob/4c4b00b/downloads/v0.8.5-rc1/README.md) replaces the previous test build in this branch. It includes the MAP and Levels changes from `eab5afe`. The SAVE screen keeps the project warning after a single-city save. Only a verified Save All re-enables automatic project saves. The [timing report](https://github.com/mdmarinato/MDMA/blob/4c4b00b/docs/qualification.md#candidate-timing-and-memory) and [FM-1 checklist](https://github.com/mdmarinato/MDMA/blob/4c4b00b/docs/hardware.md#085-rc1-trial) cover the new package. Defer changes to the MGR6 default until physical testing and rollback are complete.

### Repository audit

- The 0.8.2 tag and main both pointed at `fa0205f` at the start of the trial. All 22 merged PRs (#1–9, #11–12 and #16–26) have their merge commits on that line. All 17 local tags match the remote. Both published firmware assets (0.5.7 and 0.8.2) passed their release checksums and matched the repository files. The released 0.8.2 editor also matched its tagged HTML.
- PRs #10 and #13–15 closed without merging. The heads of #13–15 are already ancestors of main. #10 only changed the old 0.5.7 checksum instructions. The [install guide](install.md#verify-the-download) covers the current files.
- [PR #26](https://github.com/mdmarinato/MDMA/pull/26) includes the historical [0.9.0-rc4 package](https://github.com/mdmarinato/MDMA/tree/51d475d/downloads/v0.9.0-rc4). Its SHA-256 is `a19699e445211c9ffce6201e81bd067a73d92b4b73db2882657c30c4519f9f59`. A fresh RC4 build matched the archived package byte for byte and passed all eight quick checks. ARP sounded after boot, after muting all layers together and after switching them off individually. The RC4, 0.8.2 and original PR #27 packages matched their respective manifests. Each build has its own checksum.
- [PR #27](https://github.com/mdmarinato/MDMA/pull/27) was the only open PR. Its 11 commits through `eab5afe` already included the full main history. The previous test package predates the live controls. Use the pinned firmware and matching editor for the current trial.

## 26. RC2 audio and storage checks

[0.8.5-rc2](../downloads/v0.8.5-rc2/README.md) adds the [SYSTEM test](lab.md#scope-and-diagnostics), read-only details, plain-language save modes and clearer ARP prompts. The firmware and matching City Designer are pinned at `6f924e3`. The original RC1 remains available through its [pinned guide](https://github.com/mdmarinato/MDMA/blob/4c4b00b/downloads/v0.8.5-rc1/README.md).

- A host regression reproduced an older autosave approving a newer conversion. A verified background write now leaves the current permission unchanged. A failed verification protects the affected pair.
- A dedicated mixer path for the last protection tier, cached shelf gains, silent voice checks and grouped roll timing reduced the 60 MHz stress peak from 5,217.88 to 4,611.58 µs. The 100 MHz stress peak rose from 3,420.21 to 3,760.25 µs. No deadline or test workload was relaxed.
- See the [measurements](qualification.md#candidate-timing-and-memory) and [device checklist](hardware.md#085-rc2-trial). Physical playback, flash recovery, USB restore and rollback still need a device trial before approval.

## 27. Play controls and protected migration

Integrated the current PR #27 mixer, audio meters and write protection with four temporary gestures, pattern transfers and a saved-state USB snapshot. The development build has a separate checksum. The RC2 editor and firmware stay pinned together. See the [software report](qualification.md) and [open hardware trial](hardware.md#085-rc3-trial).


## 28. One firmware for live performance

RC4 at `ecc1347` incorporates the [FM-1 feedback](live-controls.md) after playing RC3. The same binary includes both skins, manual scene changes, live sound editing in MIXER and 16-step overdubs in LIST. The earlier save protections and pattern transfers remain in place. See the [bench results](qualification.md) and [physical trial](hardware.md#085-rc4-trial).
