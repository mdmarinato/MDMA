# P3 · Stability baseline (stage 2)
Base: eb71b650ad5ac9f5efb8e811555faa2b0712302b (MDMA 1.2.5).
Only offline test harness changes. No firmware binary, ISR, DSP, UI or clock changes.

1. Apply the supplied patch after the stage-1 baseline, review overlap and run:
   `node --test firmware/tests/test-audio-window-metrics.mjs`
2. Verify the exact FWSC and emulator hashes before testing. Normal run first:
   `MDMA_LCD_TIMED=1 node firmware/tests/audio-budget.mjs "$EMU_DIR" "$FW" 60 stress`
   Repeat at 100 MHz, and with city, dry, lab, studio. Keep ordinary logs.
3. Diagnostic only:
   `MDMA_LCD_TIMED=1 MDMA_BLOCK_TIMING=1 node firmware/tests/audio-budget.mjs "$EMU_DIR" "$FW" 60 stress`
   Repeat 100 MHz. BLOCK_TIMING includes p50/95/99/max ISR service time only if each callback was observed individually. Otherwise null, with zero/multiple/invalid observations. Diagnostic resets the high-water word; can affect a displayed peak and is not ordinary benchmark evidence. The current harness does not measure IRQ dispatch latency, missed DMA interrupts, tier state, physical CPU or end-to-end latency. Two per-channel hashes are WASM Float32 stream bytes, not native integer DAC PCM. Compare exact runs on the same image, emulator, mode, seed/tier and input; use existing compare-audio exact for native PCM.
4. Eight-strip scenario (requires valid fixtures/verified gesture route): create a known Sample and Vocal take (no private recording), enable six synth strips plus Vocal/Sample, preserve phase and assert each individual stem/meter has nonzero expected signal within a full pattern cycle. A combined output energy check is insufficient. Exercise FX, SCOPE, CITY, pattern, scale, external clock and UI changes; verify downbeat and no stuck note. Use fixed capture and route isolation before combined run. Do not claim this scenario covered by existing stress mode (six synth lanes).
5. Test network/USB/BT only in supported coexistence combinations. Use distinctive local PCM markers in each source; pause/disconnect/reconnect under sustained groove, validate no stale frames or take loss; record queue drop and occupancy separately. Verify SAVE cancel/confirm and safe quiet-window completion; preserve previous valid flash copy. Actual power-loss test on disposable backed-up physical unit only, with operator authorization.
6. Tier/IRQ entry/DMA sequence counters require a separate diagnostic firmware with explicit reviewed timer provenance, bounded single-writer memory, no logging or allocation in ISR. No proposed production changes until paired PCM and timing evidence. Record exact image SHA, tier, clocks, sample input, LCD setting and all limits. Acceptance: zero unexpected late/lost frames, crashes/stuck notes or unexplained changes; declared RF interruption counted and clean recovery. Host, emulation and physical results separate.

Verified here: node --check harness; 5/5 synthetic helper unit tests. No emulator dist was available and no 8-strip, RF, hardware or real timing result is claimed. 

## Integrator's observed baseline

The public FWSC SHA-256 was `25af7b97c4fa69b33f0fe393e4731537a5526d04dc85537502ced7fc2785e403` (bit-for-bit rebuilt). The official web emulator files were SHA-256 `d82d6bb172bf275e89789dadee47adde7afa291c14cd643cd9e59b49ee3830bd` (WASM) and `0ed468667f668f3c471038ce6ba5cb4ac10bff51cb05b3b459552210e5d531d1` (JIT). With timed LCD, baseline bench passed 24/24 across 63,422 timed blocks, zero observed late blocks, minimum margins 16.56% (60 MHz) and 38.57% (100 MHz).

The 40-second stress workload at each clock had 6,891 exact callback observations, zero multiple/invalid observations, zero late blocks and the same maximum service time with/without diagnostic: 4,771.17 us (60 MHz) and 3,368.17 us (100 MHz). Diagnostic p99: 4,700.42 / 3,192.04 us; margins 17.78% / 41.95%. The Vocal LFO soak with the archived ELF verified four slots at 100 MHz, 22.29 seconds and 3,839 timed blocks, no short/late blocks, 33.64% margin. These are emulator observations, not physical timing. The stress route exercises six synth lanes, and Vocal has a separate soak. No documented streaming PCM injection endpoint was identified in this emulator module's exports for USB/BT/RF Sample acquisition, so eight simultaneously audible strips, external I/O, stack watermark and actual device jitter remain open.
