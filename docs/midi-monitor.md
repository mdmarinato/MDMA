# MIDI Monitor

Double-tap **GLO**, select **MIDI MONITOR** under Diagnostics and open with **OCT+**. Turn **KNOB1** to choose USB, TRS or Bluetooth Low Energy (BLE). Turn **SELECT** for five reports. **ENV** resets the selected port's counters, keeping current keys and transport state. **OCT-** returns. MIDI Learn remains separate.

![Clock](screens/v0.9.5/mode-12.png) ![Traffic](screens/v0.9.5/report-2-12.png)

| Report | Reading and next check |
| --- | --- |
| Clock | Estimated tempo at 24 ticks per quarter note, mean absolute and peak interval deviations, maximum gap and early or late ticks. A tick below half or above 1.5 times the smoothed interval counts as unusual. Check for a tempo change first. |
| Sync | Active clock sources over the last 500 ms, ticks, starts and resumes, stops, repeated transport states and timeouts. LOST means over 500 ms without ticks after Start or Continue. Compare with the clock chosen in GLO. Multiple sources can be deliberate. |
| Traffic | Total decoded messages, identical consecutive channel messages within 2 ms, malformed data and peak messages per 10 ms window. A burst reaches 16 messages. BLE also counts actual queue overflows. USB and TRS queue occupancy is unavailable. |
| Notes | Distinct keys down by channel and pitch, repeated attacks before release, unmatched releases, channel clear messages and the last channel and status in decimal. A note-on with zero velocity releases the key. |
| Held keys | Keys down across successive eight-second snapshots appear after 8–16 seconds. The first channel and MIDI note identify a key to check. A held pad can be intentional. |

Measurements use the instrument's millisecond clock as the foreground drains decoded inputs. USB batching, display work and BLE scheduling can change observed timing. Repeats and bursts are clues. They cannot establish packet loss. Sustain, a voice's release tail and the physical duration at the sending device are outside this measurement. Filtered packets and traffic handled exclusively by the platform are invisible. Monitoring leaves routing, retriggers and transport control intact. The monitor keeps counters in RAM only.

For a repeatable check, send Start at 120 BPM, then 24 ticks over half a second. Hold one note for 17 seconds, release it, then send Stop. Repeat with a second input. Compare isolated runs before enabling both clocks together.
