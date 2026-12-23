# DJ/MIDI qualification — controlled USB-FB phase fix

The released MDMA 1.2.5 image remains unchanged. This qualification branch changes only one production statement (with comments): on USB session loss, clear the measured BPM window, keep the substep count for an explicit Continue (FB), just as Stop/Continue does. Start (FA) and a change of clock source still reset position. Loss still stops the transport and releases the USB-owned input; clocks alone do not restart it.

## Reproduction and evidence

With the pinned Dinghy checkout (see prepare-dinghy.sh), run the test-midi.c host suite as in run-all.sh. On the old source with the new test, the assertion failed: USB Continue phase 1, resumed pulse 1, expected 2, got 3. On the patched source, six substep phases match Stop/Continue, including repeated disconnect, rival MIDI ports, clocks while stopped and explicit Start. The advanced panel test verifies clock-source reset USB/TRS/internal/USB and retained layer mask. The ten adjacent quick suites and rc-host passed.

A local diagnostic candidate with a distinct RC identifier was compiled using the pinned toolchain and SDK, with no manifest or release changes. Its SHA-256 was a557c2cb3f87cb4fa56fb4bde466c52ad00fb06c7c493459249360724ed20c6c. Static application, RAM code/loop, data/BSS and pool were identical in allocated byte counts to the 1.2.5 baseline. With the same emulator, exact PCM for PLAY and six active synth lanes matched the public image in 363,520 + 406,528 stereo frames at each of 60 and 100 MHz. The complete timed-LCD candidate bench also passed 24/24, 63,422 timed blocks, zero late blocks and unchanged minimum margins of 16.56% / 38.57%. A second independent build with the added qualification tests and documentation reproduced the same candidate SHA byte for byte. This does not establish all routes, physical jitter or actual DAC output.

## Physical qualification — NOT RUN

Back up CITY data; keep master low, monitoring/loopback off, use independent power for intentional USB disconnection. Record the exact loaded SHA, physical hardware revision, cable/pinout, host/interface version, clock route, sample rate and city.

- Check K3 LINK arm/disarm, K1 slow detents and rapid gestures, HELP, focus exit, SAVE, disconnect/reconnect. Expected bytes BF 14 01/7F; while armed local gain remains unchanged, left chooses local gain, reconnect requires deliberate rearm. Record intentional coalescing and latency rather than assuming one event per detent.
- Exercise FA/F8 (24 PPQN), FC/FB with six substep offsets. Compare stopped/resumed versus USB disconnect/reconnect on independent power. Competing TRS clock and F8 while stopped must not resume USB transport. Explicit FA resets; check 400/600 ms gap and USB/TRS/internal transitions. Capture MIDI bytes and attacks on a common timebase.
- Hold matching notes from USB and TRS, repeat BLE if supported, and remove one source; other ownership must survive. Check CC123/CC120 channel behavior, MIDI Learn and REC.
- USB PCM16 playback 44.1 kHz, record 44.1/48 kHz; MIX/SYNTH/RADIO/SILENT. Distinguishable local/remote audio, monitor muted then low. Test local input loss, whole USB loss, capture start/mid/ready, BT RX separately. No duplicate return, stale frames, unintended clicks or lost previous take.
- T08: 30 min per route at 120 BPM (internal, USB, TRS), then other documented tempos only if stable. Retain indexed beat/frame capture, no renumbering missing/duplicate beats; use tools/t08.py with measured offset and sample rate. Report phase p95/max, drift and actual failures rather than pairing status.
- MDJ on a second FM-1 or compatible FM Sampler host: distinct input/output ports and supported mapping via the existing e5_deck_midi.py bridge, no feedback. Begin at zero level, verify CC and destination behavior both ways, disconnection and explicit return. No additional protocol is proposed.
- LIVE A/B isolation, 30 min initially, with distinct sources and 100 control events per condition. Report p50/p95/max control and audio timing separately, clipping, hangs, recovery and preserved internal Deck A. A slave may stop on master loss by design.

No physical FM-1, external MIDI device, RF test or MDJ/Android target was available. The bench is a plan, not a result; do not publish a new release based on it.
