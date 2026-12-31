# MDMA × LittleSeed — connection and bench matrix

MDMA (M-VAVE FM-1) and LittleSeed (Cardputer ADV) are independent
instruments. Choose one clock leader per performance and one path per
MIDI endpoint. The website is an optional visual/capture workspace:
it never has to generate the instruments' audio or their clock.

## Choose a route

| Goal and profile | FM-1 / MDMA | Cardputer / LittleSeed | Qualification |
| --- | --- | --- | --- |
| **Direct BLE, LittleSeed leads** | Enable MIDI I/O, select **GLO → CLOCK → BLE FOLLOW**. `MDMA_BLE_INTEROP_LAB=1` | Separate compile flag `SEED_BLE_MIDI_PROBE`. While disconnected: `ble leader`; `ble scan`; `ble connect MDMA-xxxx` using the current exact name. Stop/play locally to arm from a fresh start. | Native leader/follower logic and prepared ATT stack tested; target links built. Physical pair, jitter and phase untested. |
| **Direct BLE, MDMA leads** | Enable MIDI I/O and choose **BLE LEAD** while stopped; play only after central subscribes. Same MDMA flag. | `ble follower` while disconnected, scan/connect as above; load one local scene first. Remote Start owns transport; local transport changes disarm it. | Render-phase clock/receiver state tested on host; target links built. Physical pair untested. |
| **Wired, LittleSeed leads instead** | USB MIDI input, select **USB** clock; alternatively proper TRS MIDI input and select **TRS**. | Separate `SEED_USB_MIDI_PROBE=1`: connect both USB devices through a real host, `usb arm leader`, fresh stop/play. | USB packet and owner fixtures, host route and target compilation passed. Enumeration, CDC console, jitter and hardware routing untested. |
| **Wired, MDMA leads** | Separate `MDMA_USB_LEAD_LAB=1` build. With the host connected and transport stopped choose **USB LEAD**. | Separate `SEED_USB_MIDI_PROBE=1` build. Load a scene, select `usb arm follower` and route FM-1 output to Cardputer input through the host. | Virtual packet handoff at 60/120/240 BPM. Hardware timing and delivery untested. |
| **Visuals only on the site** | Enable `MDMA_VISUAL_MIDI_LAB=1`; connect FM-1 USB data cable to browser host. | No visual rendering or extra connection needed; can use the separate BLE profile. | VS/1 host tests, browser fixtures and MDMA BLE+VS target matrix passed; real USB permission, RF, audio timing and capture untested. |
| **Native radio without a browser** | Separate native-only, isolated fixture lab: `MDMA_NATIVE_ONLY_LAB=1` plus UI/full-record bench flags. | Independent instrument; not needed for radio. | Synthetic host radio fixtures and target link budgets only. Native radio plus BLE/VS has not been qualified. |

The flag names in this table identify compile-time profiles, not
universal shell commands. Use the linked build recipes for each repository.
One MDMA can expose USB MIDI and BLE MIDI in the combined lab profile;
LittleSeed's BLE and USB probes remain **separate** builds, not a dual
transport mode. The FM-1 3.5 mm MIDI jack is **input only**, not its
headphone output. Both USB-C connectors operate as devices in these
profiles, so a direct passive device-to-device cable is not a qualified
host solution. A proper MIDI transmitter and Type A adapter can supply
the FM-1's TRS input from an external source; the Cardputer UART path is
not implemented by its USB probe.

## Notes are not clock, and monitoring is not transmission

- MDMA's lab sends the existing local-origin MIDI output notes to the
  subscribed BLE central. Incoming notes are never mirrored back; ready
  peers release only their owned notes on loss.
- In LittleSeed's reciprocal BLE profile, `ble notes on` enables an
  optional bounded, eight-voice **audible sine monitor** for received
  notes. Use `ble tx notes on` with an explicit leader role for local
  sequencer TX. The remote monitor does not change track synths.
- In LittleSeed's separate USB build, use `usb arm follower` for remote
  transport, `usb arm monitor` for notes alone or `usb arm leader` for
  clock TX. Before arming a leader, `usb tx lanes 4` and `usb tx notes on`
  limit sequencer TX to lead notes. The default lanes are 1/2/4/5. Opt into
  the audible receive monitor separately. CC123 clears remote channel
  ownership. General remote track control is unavailable.
- MDMA BLE LEAD and USB LEAD produce Start/Clock/Stop; MDMA has no Continue-producing
  pause. LittleSeed leaders support Continue. On loss or timeout, follow
  each receiver's documented re-arm policy; pulses alone do not restart.

## Local channel volume

In **USB LEAD** or **BLE LEAD**, turning an FM-1 MIX volume knob sends
CC7 on the corresponding channel (1–6) over the selected link. Only
an actual change from that knob can transmit. Incoming controls and
scene recalls never generate CC7. Fader updates are best effort and
are skipped when half the queue is occupied to leave room for timing
and releases. A skipped value is not replayed.

With the [LittleSeed monitor](https://github.com/mdmarinato/littleseed/blob/b7d4d26267e945549945523c9d019ceaab1d851a/docs/usb-midi.md)
enabled, CC7 scales remote notes on that channel. Zero keeps held notes
silent until the fader rises or the notes are released. It cannot
unmute a disabled monitor or change the local scene. LittleSeed does
not mirror fader changes to the FM-1.

## Wired leader lab

Build from the repository root with
`DINGHY_DEFS=-DMDMA_USB_LEAD_LAB=1 python3 firmware/build.py build`
in a separate checkout. Do not combine it with the BLE interop profile.
Use one host route with no return or MIDI Thru. In **GLO → CLOCK**, turn
back one position from INTERNAL while stopped. The choice lasts for this
session only. Start locally after both instruments are ready.

The audio renderer schedules 24 pulses per quarter. The foreground admits
Start and downbeat together, waits for the due millisecond, and disarms on
late or stalled output. It attempts Stop when the ring has room. USB loss
clears queued data. A packet leaving the ring does not confirm delivery.
On a warning, stop both instruments, check the route, re-arm and start
again. A reconnect never restarts playback by itself.

Run `firmware/tests/usb-lead.sh PREPARED_DINGHY LITTLESEED LITTLESEED_SHA`
to exercise the patched encoder and LittleSeed decoder and follower with a
virtual endpoint and an observer in place of LittleSeed's audio engine.
The millisecond offsets in that fixture are simulated. They cannot measure
USB latency, RF performance or audible phase.

## Follower tempo and BAR capture

In the interop build, USB, TRS and BLE followers report a measured tempo
only after 24 consecutive intervals from the selected input. Start and
Continue require a fresh measurement. A gap outside 8–70 ms or an adjacent
interval ratio above 1.5 resets the observation. After 70 ms without a pulse,
the display shows `--`, Reader says “Unknown” and VS/1 reports zero BPM.
Batched arrivals may hide the tempo even on a working link. No substitute
pulses are inserted. The DSP retains its working rate independently.

With an external source selected, **BAR** needs a running clock and a
qualified 60–240 BPM estimate. At 40 BPM the sequencer still follows the
observed ticks, but BAR refuses capture. Short capture remains available.
This gate applies at the capture request. It cannot reconstruct wire
timestamps, detect every dropped pulse or prove acoustic alignment.

## First physical rehearsal — separate authorization required

1. Keep verified stock images, recovery procedure and project/sample
   backups. Record exact lab profile and commits; do not install a
   diagnostic image just because it linked.
2. With Wi-Fi off, use BLE alone. Prove one direction at a time using a
   local test scene: Start, 24 PPQN clock, Stop, distinct notes/monitor
   behavior, held-note release and reconnect. Measure real jitter, drift,
   speaker alignment, audio underruns and memory headroom.
3. Rehearse the wired alternative separately. Disable MIDI Thru/DAW
   loops and check each physically enumerated input and output. Do not
   run the BLE and wired routes in parallel as an echo loop.
4. Add only FM-1 USB VS/1 to the already-proven BLE pair. In the
   [local cockpit](performance-cockpit.html), open Visual mode, explicitly
   choose the FM-1 USB input/output and subscribe. Unavailable metering
   remains unavailable; local audio permission is separate. Test projection,
   recording, USB congestion, and isolated disconnect. Do not route
   visual SysEx into the host MIDI bridge or another instrument.
5. Close the BLE/visual test before starting the separate private native
   radio fixture. Verify browser-free startup and transport on the exact
   native build before any public station or combined profile.

## Canonical references

- [MDMA BLE controls and ownership](advanced.md#connecting-external-audio)
  · [MIDI Monitor](midi-monitor.md)
- [LittleSeed BLE leader](https://github.com/mdmarinato/littleseed/blob/b7d4d26267e945549945523c9d019ceaab1d851a/docs/development.md#experimental-ble-midi-leader-for-mdma-separate-probe)
  · [Reciprocal follower and note monitor](https://github.com/mdmarinato/littleseed/blob/b7d4d26267e945549945523c9d019ceaab1d851a/docs/development.md#experimental-reciprocal-ble-follower-and-optional-note-monitor)
  · [LittleSeed USB profile](https://github.com/mdmarinato/littleseed/blob/b7d4d26267e945549945523c9d019ceaab1d851a/docs/usb-midi.md#explicit-local-roles)
  (experimental branch references; in local clone, use the same paths).
- [Wired host route and exact host commands](usb-midi-bridge.md)
- [Visual-mode controls](visual-mask.md) · [VS/1 wire contract and
  combined BLE/VS target/host evidence](visual-signals.md#ble-midi-coexistence-qualification)
- [Native-only radio build and physical test gates](../labs/native-radio/BENCH.md)
  · [MDMA hardware test plan](hardware.md)

Host tests and target links are engineering evidence, not proof of
physical compatibility or a release. No hardware qualification is
claimed here.
