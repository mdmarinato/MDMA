# MDMA roadmap

A user confirmed the [0.8.1](../downloads/v0.8.1/README.md) startup animation on a physical FM-1. The [timing results](lab.md#emulator-results) come from the emulator. First-input behavior, sustained audio timing, recovery and MIDI still need [device checks](hardware.md).

## Next priorities

1. **Protect existing saves.** Test recovery from a 0.6.2 snapshot with a valid older sector and an invalid newer one. Verify that users can export the last valid set and keep unknown flash contents intact. The current fix prevents new invalid writes and leaves damaged sectors untouched.
2. **Increase timing margin.** Target at least 10% worst-case headroom at 60 MHz. Repeat all ten workloads and compare peak time, late blocks and audio before and after each change. Use 100 MHz for interactive testing.
3. **Check browser playback.** Reproduce the reported Firefox audio overload on the original setup. Record host, browser, clock and audio settings alongside firmware timing and starvation counters.
4. **Differentiate city arrangements.** Compare generated bass, lead and pluck patterns across recipes. Evaluate distinct default arrangements on new cities while keeping older saves reproducible.

## Follow-up

- Record [device tests](hardware.md) with the firmware hash and compare the Firmware Hub download with the published package.
- Verify eight-city round trips before expanding the save format.
- Evaluate tiled rendering if physical measurements show memory pressure.
