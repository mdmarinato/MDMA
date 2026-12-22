# MDMA · Performance tools

[Studio, project mode and export](production.md) · [Software report](qualification.md)

[Overview](../README.md) · [Build](build.md) · [Release notes](../downloads/v0.9.6/README.md) · [Roadmap](roadmap.md)

Use 100 MHz for interactive play. For physical checks, see the [FM-1 checklist](hardware.md).

## First minute

1. Start playback. Press EDIT + LFO for ROUTES. Use OCT- or OCT+ until BASS appears.
2. Select slot 1 with SELECT. Set knob 1 to SINE, knob 2 to FLT, knob 3 to +24 and knob 4 to 1.0 Hz. The cutoff moves at 1 Hz. Set knob 3 to zero to hear the base sound again.
3. Tap REC to cycle through ENVELOPE, TUNING, MUTES, SCOPE, STUDIO, LEVELS and back to ROUTES. HOME exits to LIST. From MAP, REC opens SCOPE directly and leaves the stage modulation page.
4. To check the overload protection during a set, open MIXER → SEL → ENCODER TEST → OCT+. Check the late block counter in SYSTEM before and after the set.

| Mod Routes | Envelope | Fine Tune |
| --- | --- | --- |
| ![Four modulation slots](screens/prisma-matrix.png) | ![Envelope controls](screens/prisma-contour.png) | ![Independent pitch class offsets](screens/prisma-tuning.png) |

| Drum Mutes | Scope | System |
| --- | --- | --- |
| ![Four drum mute groups](screens/prisma-groups.png) | ![Live stereo meters and spectrum](screens/prisma-scope.png) | ![Firmware and device diagnostics](screens/prisma-system.png) |

**Jump to a tool.** From any of the seven tools, hold REC for 350 ms. Turn SELECT and release REC to enter the highlighted tool. Use OCT- and OCT+ to change the selected layer in ROUTES, ENVELOPE, TUNING and MUTES. PRESETS also works. Changing the layer leaves the tempo and tool selection intact. The header identifies the layer you will play. Tuning still applies across pitched layers, Mutes controls drum lanes and Scope shows the full mix.

## Modulation and tuning

Each layer has four routes. In MGR6 these and the other tool settings are temporary. To retain them, use [project mode and save all cities](production.md#step-memory-and-migration).

| Control | Range or behavior |
| --- | --- |
| OCT- / OCT+ or PRESETS | Choose a layer. |
| SELECT | Choose one of four slots on that layer. |
| Knob 1 | OFF, sine LFO, triangle LFO, envelope or velocity. |
| Knob 2 | Volume, pan, filter, resonance, reverb send, delay send, phaser, saturation or pitch. Pitch acts on pitched oscillators. Noise remains unpitched. |
| Knob 3 | Signed depth from −127 to +127. The mixer sums the routes and clamps each control. Pitch is limited to approximately ±11.6% in frequency. |
| Knob 4 | LFO rate from 0.1 to 12.0 Hz in 0.1 Hz steps. Envelope and velocity ignore rate. |

In ENVELOPE, knobs 1–4 set attack, decay, sustain and release. SELECT sets curvature and ALGORITHM sets amount. From LIST, press EDIT + ENV. SEL shows an existing active envelope route or connects the envelope to Filter in a free slot. Edit a route with LFO if all four slots are occupied. A time setting specifies the number of control blocks for a full-range ramp, plus one block. Shorter level changes finish sooner. Manual gates sustain while held. Percussive triggers have a bounded hold. The graph is a schematic of the control envelope.

In TUNING, SELECT chooses one of twelve pitch classes and knob 1 adjusts it by up to 50 cents in either direction. Offsets repeat by octave. Incoming notes keep their MIDI note numbers. The outgoing MIDI stream does not transmit a tuning table.

## Live edits

- **Mute groups.** Set lane mutes on drum SEQ. Hold SEQ and tap SEL. In MUTES, SELECT chooses a scene. Turn knob 1 clockwise to capture its six mute bits, counterclockwise to forget the group, or turn knob 2 to recall immediately. Stored groups apply at the start of each bar for the manually selected scene. EMPTY leaves the current mutes in place. Drum Mutes follow the four scene names across cities during the session.
- **Undo.** In SEQ, release the steps and press REC to undo or SEL to redo. The history stores six edits including kept takes, applied rhythms, pattern pastes and variation changes. A load or reset invalidates undo. REC on a held step clears its current edit bank.
- **Step memory in 0.9.6.** PROJECT offers 64 shared records. The count marked FREE shows remaining records. An older MGR6 save opens with automatic writes paused. [Back up the original before converting](production.md#step-memory-and-migration).
- **Step memory through RC2.** MGR6 still reserves 16 persistent records across all cities. In SYSTEM turn knob 1 clockwise to enable 48 additional records in RAM. The first 16 slots remain persistent. RAM+ appears in SEQ. The number on SYSTEM counts overflow records. Clear those records before disabling expansion. Edits that toggle drum hits can still change the persistent pattern mask.
- **Session limits.** MGR6 excludes the 48 extra records from saves and backups. MGR7 can store all 64 records. Undo history and uncommitted drafts are always temporary.

## Scope and diagnostics

SCOPE takes a 512-frame mono average before the device master control. The audio service publishes a complete snapshot, then stops writing until the panel consumes it. The panel draws 216 samples from a rising zero crossing when available. Twelve triangular-window Goertzel measurements cover selected frequencies from 86 Hz to 11.6 kHz. L and R show the individual channel peaks. SELECT cycles a separate meter through the eight LIST strips, including Vocal and Sample, without changing the mix or the trace. These are relative digital indicators. Opposite-polarity channels can cancel in the trace.

Open **GLO → SYSTEM → OCT+**. Press GLO to return. Press **SEL** to start a new audio measurement. The timer continues on other pages. Opening encoder calibration in MIXER also restarts the measurement.

| Readout | What to check |
| --- | --- |
| AUDIO HEADROOM | Time left in the slowest 256-frame block since the reset, rounded down to a whole percent. Higher is better. The block budget is about 5.803 ms. |
| LATE BLOCKS | Blocks that exceeded the budget since the last meter reset. Aim for zero. This counts firmware deadlines. It cannot detect all USB or browser glitches. |
| AUDIO | The current processing mode. FULL QUALITY means the full signal path is available. A reduction can stay active after the peak has passed. |
| SAVE MODE | CITIES identifies older projects. 0.9.6 starts new projects in PROJECT, which includes Studio and other project settings. Only the first page accepts storage adjustments. |

Turn **SELECT** for the peak block time, late blocks since boot, memory use, display time, MIDI statistics and save format. Resetting the audio meters leaves the lifetime count intact. MIDI Start resets the MIDI timing history. Continue excludes the paused interval. Rapid tempo changes can count as long intervals.

**Safe boot.** Hold HOME while starting the emulator, then release it when SYSTEM appears. This bypasses city loading, blocks city saves, CITY BACKUP operations and USB city transfers, and leaves the existing flash contents intact. Restart normally to return. The platform's OCT- rescue path remains separate. The pinned Dinghy flash allow-list includes Puya P25Q80 and UC25HQ80. Unknown chips stay blocked.

## Processing under pressure

The firmware checks elapsed time every 32 frames during a 256-frame block until the compact path takes over. When load rises, it can fade the room return, reduce the number of voices, lower the drum rate and simplify effects. If the compact path stays busy, the phaser fades to dry over eight blocks. The last tier retains an outer-band EQ shelf, a simpler cutoff and the delay send. The mode reads REDUCED EQ / PHASER OFF. Full processing returns after eight consecutive seconds at or below 60% of the block budget. For a listening comparison, record both the mode and the headroom.

The mixer repaints individual columns and parameter cards. Melody SEQ refreshes the old and new playhead strips. Live updates slow from 40 ms to 80 or 125 ms under pressure. A complete RGB565 canvas remains available for full page changes. Its size and the remaining static memory are measured at link time.

## Emulator results

The [software report](qualification.md) lists measured margins, sound comparisons, memory use and browser limits. Run [the full benchmark](build.md#run-the-tests) before comparing a change. The emulator checks software behavior. Physical flash, audio timing and stack peaks remain separate device checks.

### Emulator input checksums

```text
02b623a0d59d280ccbd37dc0d491f9b2295bee9f2ed71562fb1d79de61a34de6  fm1_web.wasm
0ed468667f668f3c471038ce6ba5cb4ac10bff51cb05b3b459552210e5d531d1  jit.js
```
