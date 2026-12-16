# MDMA 0.6.2 for M-VAVE FM-1

**Test build for hardware evaluation.** [Download and verify this build](install.md). Prisma and Classic are two display skins in the same firmware. They share the engine, menus, controls and save format.

[Controls](controls.md) · [Performance guide](performance.md) · [Compare skins](skins.md) · [City Designer](backup.md) · [Build and test](build.md)

## First minute

Start DRUMS in LIST. Tap SEQ and select DRUMS with knob 4. Tap any of black keys 5–10 to mute its row, or hold LFO and tap one to isolate it. Release LFO and add other rows freely. Black key 11 unmutes all six. Return to LIST and press REC to switch the display while the beat continues.

## Changes

| Area | What to try |
| --- | --- |
| Drum sequencer | Independent live mutes and solo. The extra shaker follows HAT. Muting OPEN lets the closed hat play when they coincide. |
| Display | Prisma and Classic share navigation, state and controls. The active bank, per-knob values, K1–K4 labels, GLOBAL prompts and A/B status make the current action visible. |
| Knobs | Slow turns step by one, fast MIX and FX turns reach ten units per click, and EQ stays at 1 dB. Swing covers 0–40% on the device and in City Designer. |
| Arpeggiator | Hold notes and adjust direction, subdivision, octave span and gate. |
| Melodic steps | Enter notes, rests and ties on BASS, PLUCK, LEAD and SPARKS. Return a step to AUTO to hear the original phrase. |
| Parameter locks | Offset the drum filter, resonance, reverb and delay for a single step. Shape tone per lane. |
| Step rules | Set probability, bar condition and up to four strikes per step. Rolls retrigger the main voice on demand. |
| Scene chains | Loop up to eight bars in any order, with changes on bar boundaries. |
| Performance | Combine lane solos, fills of 1–16 steps, layer breaks and queued city changes. |
| Sound | At normal load SAT evaluates the nonlinear residual at the sample and midpoint. A linked soft knee preserves the stereo ratio on peaks. Under load the engine can reduce reverb, omit the extra shaker and simplify overlapping drum hits. |
| MIDI | Eight mixer and effect CCs, session learn, sequenced notes and arp output. Continue resumes position with a fresh tempo measurement. |
| Snapshots | Store two live mixes and recall their layers, drum mutes, EQ and effects. |
| City Designer | Edit a set offline, create cities, send a backup over USB or share JSON. The editor checks shared step records and shows their count. |

## Saves and compatibility

- The main save still occupies 4,072 bytes. An MGR6 set holds 16 shared records for step shapes, melodic groups, rules and locks. The panel reports when the pool is full.
- CURRENT CITY now pauses autosave so other cities stay untouched after 33 seconds of silence. SAVE ALL or restart to resume. A restart discards unsaved edits.
- USB restore now waits for the committed data to match the staged bytes before applying it in memory or reporting success. An interrupted flash write can leave a protected slot. Keep the original backup.
- New step types can make a save unreadable to older firmware. Export the original JSON before upgrading. POINT is separate from the JSON backup. The skins, mutes, ARP, chain, MIDI assignments and mixer snapshots are session settings.

## Audio under load

MDMA still uses its own six layers. Mono strips run EQ, filtering and insert effects once before panning. SPARKS keeps separate left and right paths. The output and sequencer keep the DAC clock throughout.

The renderer checks its elapsed time after each block. Press **REC in MIXER** to read the current guard and reset the displayed peak measurement.

| Display | Trigger | Audible trade-off |
| --- | --- | --- |
| OFF | Normal operation | Full drum rate and normal voice pools. |
| REVERB OFF | Above 75% of the block time | Fade out the room return, skip the auxiliary shaker and simplify overlapping drum hits. New PLUCK and SPARKS hits each reuse two voices while older tails decay. Their filters update less often. |
| DRUMS 22K | Above 82% | Also render drum voices and sends every other frame with interpolation. SAT uses the mean of the endpoint residuals at the midpoint. High frequencies and tails can change. |

Both guards clear after about eight consecutive seconds at or below 60% load. The thresholds use render time. The test counter includes the surrounding audio service work, so the measured peak can exceed a threshold before the next block adapts.

## Verification

Two clean Dinghy builds produced the same 612,218-byte package for updater ID `FM-1_63620001`. [Build instructions](build.md) · [Checksum](../firmware/release.sha256)

```text
444a28e76aebc97f96de13025f89ae6fb8f415f2db8db7c51ecc0210fed3b0a5  mdma-0.6.2.fwsc
```

- `make verify` passed 608 pattern comparisons, 64 mute masks, control and MIDI checks, PCM tests, saved data, failed writes and editor round trips. The C and browser decoders rejected the same malformed step fixtures, including duplicate keys.
- FM-1 Emu at 100 MHz exercised both skins, keys, LCD updates, saves, reboot, fills and a POINT created on 0.5.7.
- The [skin test](../firmware/tests/test-skins.c) compared a performance in Prisma with the same performance switching to Classic and back. The menu state, 106,496 stereo frames and serialized cities matched byte for byte. The delay test checked the first echo at 8,268 mixer samples at 60 BPM, the second echo and the return to idle.
- The unchanged City Designer was previously tested in Chromium at 360 and 1,100 CSS pixels for city creation, BPM and swing changes, a step toggle, JSON export and re-import, and simulated MIDI permission denial.

### Timing evidence

[FM-1 Emu](https://github.com/joakimeriksson/fm1-emu) revision `59842ca`, JIT enabled, timed LCD. The [audio tests](../firmware/tests/audio-budget.mjs) check for non-silent output and missed deadlines. Each 256-frame block has 5,802.67 µs at 544 timer ticks per frame and a 24 MHz timer.

| 100 MHz scenario | Blocks | Peak service time | Late blocks |
| --- | ---: | ---: | ---: |
| Default EQ | 6,205 | 4,965.50 µs | 0 |
| Adjusted EQ | 6,205 | 4,521.88 µs | 0 |
| Six drum lanes with rolls | 1,379 | 3,777.29 µs | 0 |
| Six layers, rolls, EQ, FX and held OCT+ at 240 BPM | 6,891 | 5,274.71 µs | 0 |

The 40-second stress peak fell from 5,527.04 µs at the start of this revision to 5,274.71 µs. The margin is **527.96 µs (9.10%)**. The default EQ peak was higher than the [published pre-release](https://github.com/mdmarinato/MDMA/blob/v0.6.2/docs/release-0.6.2.md) measurement of 4,459.42 µs.

At 60 MHz, the default test passed. Adjusted EQ, rolls and the stress test missed deadlines. Use 100 MHz for browser evaluation. See the [stabilization log](0.6.2-stabilization.md) for results and remaining tests. These measurements cannot establish physical FM-1 performance or analog sound quality.

The emulator inputs can be identified with SHA-256.

```text
02b623a0d59d280ccbd37dc0d491f9b2295bee9f2ed71562fb1d79de61a34de6  fm1_web.wasm
0ed468667f668f3c471038ce6ba5cb4ac10bff51cb05b3b459552210e5d531d1  jit.js
```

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
