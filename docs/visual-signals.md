# Visual Signal VS/1 (local experimental USB MIDI)

Render the performance entirely on the website. The FM-1 remains a musical
instrument; native radio does not need a browser to run. This read-only,
opt-in observer sends compact metadata instead of audio, images, pixels,
network credentials, raw sample data, or remote control commands. It uses
the existing USB MIDI SysEx response path, not TRS or BLE MIDI. It does
not reserve the BLE role needed for another instrument.

## Wire format

Enable `MDMA_VISUAL_MIDI_LAB=1` at compile time in a lab build. The
published firmware and default build are unchanged. Browser access uses
Web MIDI with SysEx permission and the explicitly selected FM-1 USB input
and output. Do not send these requests to other instruments. The website
must acquire the FM-1 port explicitly; if another app or host MIDI bridge
exclusively owns that endpoint, close it or choose an intentional routing
configuration. Do not forward VS/1 requests or replies through a MIDI
thru/loopback into the FM-1, Bluetooth, LittleSeed or a DAW. Only one
browser subscriber should control its lease, not multiple tabs.
All values
below are decimal except those prefixed by `0x`.

Browser requests (including F0 and F7 framing):

| Operation | Complete bytes |
| --- | --- |
| Subscribe | `F0 7D 56 53 00 01 token F7` |
| Renew | `F0 7D 56 53 04 01 token F7` |
| Stop | `F0 7D 56 53 03 01 token F7` |

Here `token` is a single nonzero 7-bit value unique to this observer's
current connection. Renew approximately every second. An inactive,
disconnected, or unrenewed session (4 seconds) produces no packets;
an expired session must subscribe again. A new subscribe replaces the
previous single observer. Standard MIDI, MAP capture (MP/1), Big Screen
(BS/2), and Reader (SR/1) retain separate protocol namespaces.

Each response is a complete 20-byte snapshot:

| Byte index | Meaning |
| --- | --- |
| 0–6 | `F0 7D 56 53 01 01 token` |
| 7–11 | uint32 audio-frame counter, base-128 little endian, highest byte ≤15 |
| 12 | currently playing city index while running; selected city when stopped |
| 13 | scene 0–3, currently playing while running; selected scene otherwise |
| 14–15 | BPM, base-128 little endian, 0–240 (0 unknown) |
| 16 | flags: bit 0 running, bit 1 last observed step valid, bit 2 layer peak valid |
| 17 | last observed sequencer sixteenth step 0–15; zero if invalid |
| 18 | normalized maximum of existing instrument-layer peak taps (0–127); zero if invalid |
| 19 | `F7` |

The flag for step is an observed position hint, **not** an exact beat
edge, particularly near a transport restart. The counter is the same
32-bit 44.1 kHz audio-frame source as existing MP/1 capture, not a wall clock or
an estimate of USB delay. Handle 32-bit wrap and reconnect/restart.
Running follows the selected external MIDI clock owner (USB, TRS or BLE)
when one is selected; internal clock uses the published render tempo.
Peak taps are only valid when the existing hardware meter is active
and the sequencer transport running. They are not a master mix, waveform,
individual hit, radio level, or microphone signal. A website needing real
waveform/spectrum information can separately request local audio input
permission and analyse the selected source in-browser.

## Receiver rules

* Accept only exact packet length, framing, manufacturer, namespace,
  version, response operation, current token, 7-bit values, and known
  flags. Reject malformed values and don't relay packets onto MIDI.
* A complete snapshot is sent at most once every 50 ms during an active
  lease, including rapid STOP/HELLO or token replacement. Existing USB
  music and reader/map traffic retain priority. A pending SysEx
  queue also drops a new VS snapshot; no retransmission or backlog (one
  already handed to the USB endpoint may still be in flight).
  Interpolate visual motion only; do not synthesize beat or sample-accurate
  MIDI clock from these approximate snapshots.
* Firmware intentionally pauses snapshots on the existing private
  Wi-Fi/radio/Bluetooth setup pages. Treat data older than ~500 ms as
  stale/offline, and resume on the next valid packet. Never block
  standalone playback, radio, or musical controls waiting for the website.
* Stop sends from the browser on disconnect, and send Stop on best effort
  when the user leaves this view. Lease provides the fallback.
* Use a distinct local audio source for visual masks if selected by the
  musician. No captured audio needs to leave the local setup.

## Tests and limits

The host accessibility test covers encoded bytes, start/keep/stop,
unsupported version, wrong token, rate limiting, queue contention and no
backlog, privacy (all three setup pages), external clock owner stop and
BPM, scene/step transitions, peak saturation and maximum layer selection,
stopped versus running snapshots, unavailable meter,
disconnect, lease and millisecond/frame counter wrap. The snapshot reads
the existing frame/scene/step and meter values using the same foreground
lock as MAP capture; it adds no audio interrupt processing, metering,
rendering, or shared BLE role.

An opt-in link using the pinned JieLi toolchain and SDK passed the target
build checks with `DINGHY_DEFS='-DMDMA_VISUAL_MIDI_LAB=1 -Werror=implicit-function-declaration'`.
Measured usage: 516,200/581,564 B application, 96,584/98,304 B data+BSS,
23,856/24,576 B RAM code/loop buffer, and 298,436/344,064 B pool. This
standalone stock-plus-VS profile is not a resource measurement of every
other experimental feature combined. The diagnostic package was discarded.
The canonical unflagged build matched the published SHA-256 exactly
(`fe5bd26058ab56d20993802d49152d4d7a090124a910f16f6cda59e982649b0d`).
Compared with that 515,776 B application, this feature costs 424 B
of flash with no change in reported static RAM, pool or RAM code use.
The repository's `make quick` suite passed 28/28.

The new wire transport is independently gated, not qualified hardware or
a released feature. Actual FM-1 USB Web MIDI permissions, measured audio
latency, physical USB congestion, and simultaneous BLE operation require
physical bench tests.

## BLE MIDI coexistence qualification

VS/1 and direct LittleSeed/MDMA MIDI use different logical paths: VS/1 on
the FM-1 USB MIDI endpoint, performance notes and clock on the subscribed
BLE-MIDI characteristic. A browser is optional for visualization; it is
not a clock leader or necessary for standalone audio. Use the explicit
lab flags separately or together, and do not include the native-radio
lab flag in this comparison.

A fresh build matrix on the same composed source (VS congestion guard and
transport authority correction included) gave the following target-link
measurements. These are diagnostic packages, not releases or RF/USB tests.

| Profile | Application / 581564 B | Data+BSS / 98304 B | Package SHA-256 |
| --- | ---: | ---: | --- |
| Stock (no lab flags) | 515776 | 96584 | `fe5bd26058ab56d20993802d49152d4d7a090124a910f16f6cda59e982649b0d` |
| `MDMA_BLE_INTEROP_LAB=1` | 518196 | 96952 | `7a7e7fb1e46a07c1d3709c956b616d749aa2acb1ce1a80ca6748b2966a1e73b7` |
| `MDMA_VISUAL_MIDI_LAB=1` | 516248 | 96584 | `809602cdc898b6ec9f76219b53e84c019b9bc07bb391ee308471d18d7956ca9c` |
| Both flags | 520116 | 96984 | `97b3118b7b5985aecb512abec9ae8141ff520e0ce60ef4ed8c1381922298fb6b` |

All four profiles retain 23,856/24,576 B RAM code/loop buffer and
298,436/344,064 B pool. A later gated BLE note-ownership fix changed the independent combined image; see the [final audited profile matrix](../labs/native-radio/PROFILE_MATRIX.md#final-integrated-source-recheck) for the updated exact link and checksum. The combined profile has 1,320 B static BSS/data
headroom; this does not certify the physical worst-case CPU or audio
deadline, and a native radio combination is not implied.

Run `firmware/tests/ble-vs-coexist.sh <prepared-dinghy> <pinned-router>`
locally. It drives the actual prepared `midi_out_event`, `ota_wire_send`,
`ep1_tx`, VS snapshot/lease and access reservation functions alongside
the pinned BLE ATT stack, replacing only hardware endpoint registers,
timing and RF with host fixtures. The test confirms:

* A pending local USB note takes priority over a VS snapshot. A complete
  20-byte snapshot uses seven USB MIDI event packets. A note arriving
  after the snapshot fits in the same endpoint transfer, unbroken.
* A stalled USB host retains at most one queued snapshot (in addition to
  any packet already in flight). New snapshots are dropped, not backed
  up. BLE clocks continue in the simulated subscriber; USB recovery
  sends the pending snapshot and note in one transfer.
* USB disconnect releases just its VS lease; BLE unsubscribe releases
  only BLE. BLE-delivered VS SysEx does not enter the USB subscription
  handler or echo through notifications. Private settings suppress VS
  without stopping the selected BLE clock. USB VS reflects the selected
  BLE follower transport and effective tempo even with all layers muted.
* Native host audio rendered with BLE clock active is byte-identical
  with the VS observer off versus on (65,536 stereo frames; 79 clock
  ticks each and 25 successful snapshots in the observer run; several
  snapshot deadlines intentionally congested).

The pre-guard fixture detected the previously possible accumulation of
multiple stale VS snapshots in USB's shared SysEx queue and delayed
music on recovery. The corrected producer checks for an empty SysEx
queue before encoding; the same fixture now passes. Never infer measured
simultaneous radio/USB timing from this host test. The physical bench
must still measure actual MIDI clock jitter, USB contention/permissions,
audio underruns, and reconnects on the FM-1 and LittleSeed.
