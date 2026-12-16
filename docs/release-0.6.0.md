# MDMA 0.6.0 candidate for M-VAVE FM-1

**Status** · Ready for hardware evaluation. The published release remains [0.5.7](https://github.com/mdmarinato/MDMA/releases/tag/v0.5.7).

[Controls](controls.md) · [Performance guide](performance.md) · [Compare skins](skins.md) · [City Designer](backup.md) · [Build and test](build.md)

## First minute

Start DRUMS in LIST. Tap SEQ and select DRUMS with knob 4. Tap any of black keys 5–10 to mute its row, or hold LFO and tap one to isolate it. Release LFO and add other rows freely. Black key 11 unmutes all six. Return to LIST and press REC to switch the display while the beat continues.

## Changes

| Area | What to try |
| --- | --- |
| Drum sequencer | Independent live mutes and solo. The extra shaker follows HAT. Muting OPEN lets the closed hat play when they coincide. |
| Display | Prisma and Classic share navigation, state and controls. Check the next scene, meter peaks, before/after values and save scope. |
| Arpeggiator | Hold notes and adjust direction, subdivision, octave span and gate. |
| Melodic steps | Enter notes, rests and ties on BASS, PLUCK, LEAD and SPARKS. Return a step to AUTO to hear the original phrase. |
| Parameter locks | Offset the drum filter, resonance, reverb and delay for a single step. Shape tone per lane. |
| Step rules | Set probability, bar condition and up to four strikes per step. Rolls retrigger the main voice on demand. |
| Scene chains | Loop up to eight bars in any order, with changes on bar boundaries. |
| Performance | Combine lane solos, fills of 1–16 steps, layer breaks and queued city changes. |
| Sound | The SAT control processes the nonlinear part at twice the effect sample rate. A linked soft knee preserves the stereo ratio on peaks. Under load the engine can reduce reverb, omit the extra shaker and simplify overlapping drum hits. |
| MIDI | Eight mixer and effect CCs, session learn, sequenced notes and arp output. |
| Snapshots | Store two live mixes and recall their layers, drum mutes, EQ and effects. |
| City Designer | Edit a set offline, create cities, send a backup over USB or share JSON. |

## Saves and compatibility

- The main save still occupies 4,072 bytes. An MGR6 set holds 16 shared records for step shapes, melodic groups, rules and locks. The panel reports when the pool is full.
- CURRENT CITY now pauses autosave so other cities stay untouched after 33 seconds of silence. SAVE ALL or restart to resume. A restart discards unsaved edits.
- USB restore now waits for the committed data to match the staged bytes before applying it in memory or reporting success. An interrupted flash write can leave a protected slot. Keep the original backup.
- New step types can make a save unreadable to older firmware. Export the original JSON before upgrading. POINT is separate from the JSON backup. The skins, mutes, ARP, chain, MIDI assignments and mixer snapshots are session settings.

## Build and verification

The source tree contains the C modules and generators directly. Only platform, USB and packaging changes remain in the Dinghy patch. The build targets updater ID `FM-1_63620001`. Two builds from separate checkouts produced this 612,218-byte package.

```text
abf7d449e720467b2a35f377809c8c2e71c2d31c7e720a83cc9e9f0bd915c556  mdma-0.6.0.fwsc
```

- Host tests cover 608 pattern comparisons, 64 drum mute combinations, early hits, rolls, fills, four melodic lanes, MIDI learn, saved data, failed writes and browser-to-firmware city round trips.
- The FM-1 emulator exercises both skins, the live key scanner, LCD updates, saves, reboots, audio deadlines and a point created by 0.5.7.
- At 100 MHz, the emulator reported zero late blocks in nine dry and nine EQ scenarios. The six-lane roll test measured 1,379 blocks over eight seconds, with a maximum of 5,672.04 µs against a 5,804.99 µs deadline. These figures describe the tested sequences. Other patterns and physical hardware can differ.
- Chromium checks cover JSON editing, import and export, a narrow viewport and a simulated MIDI transfer failure.

## Before publication

Use a physical FM-1 to check USB identification, first installation, upgrade with a backup, POINT recall, MIDI and audio under sustained load. Check contrast on the LCD at an angle and verify the recovery procedure on a test unit. See the [roadmap](roadmap.md) for evidence to record.

MDMA by [mdmarinato](https://github.com/mdmarinato)
