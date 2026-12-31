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
