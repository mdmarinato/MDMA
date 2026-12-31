# Two-device MIDI link: wired host option

This optional host utility connects MDMA on FM-1 to LittleSeed on Cardputer ADV
using **ordinary MIDI, without a browser**. It does not send audio, control firmware
updates, implement the radio control protocol, flash either device or change a release.
LittleSeed's class-compliant USB-MIDI device mode and physical bidirectional
enumeration are still prerequisites, not established by this checkpoint.

## Choose the cable route

| Route | Status and requirements |
| --- | --- |
| Both USB-C devices into a computer, optionally through a powered hub | USB MIDI host routes both directions. Use USB data cables, two distinct device endpoints and the host tool below. |
| Both USB devices into a standalone multi-device USB MIDI host/router | No browser or computer needed during performance. Example: [CME H4MIDI WC](https://www.cme-pro.com/h4midi-wc-usb-host-midi-interface/) supports an external hub and stored routing presets. Configure and verify the two routes; no purchase is assumed. |
| Direct passive USB-C to USB-C | **Not qualified.** The [Stamp-S3A schematic](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1150/Sch_StampS3_v0.3.3.pdf) shows fixed 5.1 kΩ CC pull-downs, and the [Cardputer ADV main schematic](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1178/Sch_M5CardputerAdv_v1.0_2025_06_20_17_19_58.pdf) distinguishes input and boosted output rails. The ESP32-S3 supports [USB MIDI host software](https://docs.espressif.com/projects/arduino-esp32/en/latest/libraries/usb_host.html), but this board's USB-C port is not established as a compliant VBUS-sourcing host. Do not inject external VBUS or improvise a cable. |
| Cardputer UART via proper MIDI transmitter to FM-1 TRS input | One direction only. A MIDI current-loop transmitter module plus a MIDI Type A adapter is required; no direct GPIO or headphone connection. Return via BLE or USB. Check occupied expansion pins before choosing a UART. |
| Direct BLE MIDI | Cable-free, requires compatible central/peripheral roles and a physically qualified link. |

The [FM-1 manufacturer](https://www.m-vave.com/product?id=fm-1) identifies
its 3.5 mm MIDI jack as **IN**, not OUT, separate from its stereo headphone
output. [Bigorna firmware's hardware test](https://github.com/nzimas/bigorna)
reports Type A MIDI input and bidirectional USB, and the [SLOOP FAQ](https://sloppyloops.io/hub/m-vave/fm-1/faq)
also identifies Type A, input-only TRS, and USB device mode. Type A is therefore
supported by third-party firmware evidence, not a manufacturer pinout. Verify the
specific unit with known-good MIDI hardware. Type A is tip = DIN pin 5, ring = pin
4, sleeve = pin 2; see the [MIDI Association TRS specification](https://midi.org/specification-for-use-of-trs-connectors-with-midi-devices)
and [electrical specification](https://www.midi.org/wp-content/uploads/wpforo/default_attachments/1709416667-ca33-MIDI-10-Electrical-Specification-Update.pdf).
Use a standards-compliant transmitter and isolated MIDI receiver, not TTL
serial or an audio signal. The Cardputer's [documented expansion bus](https://docs.m5stack.com/en/core/Cardputer-Adv)
includes G13 TX/G15 RX and Grove G1/G2; availability depends on the loaded firmware
and installed expansion hardware.

## Offline proof first

From the repository root, Python 3 alone is sufficient:

```sh
python3 tools/usb_midi_bridge.py dry-run --clock-source a
python3 tools/test_usb_midi_bridge.py -v
```

The dry-run emits a JSON trace of synthetic messages and expected releases.
No MIDI backend is loaded and no ports are opened. The test executes the actual CLI
with a process-local fake Mido backend, including routing, immediate echo, two
clock inputs, missing/ambiguous ports, simulated disconnect, release failure and
shutdown. It does not establish electrical compatibility, driver support,
timing jitter, USB enumeration or device behavior.

## Optional physical qualification

Only after backup and confirmation that both endpoints expose USB MIDI:
install Mido and python-rtmidi into an isolated Python environment; start with
master volume low, no DAW routing, and **MIDI Thru/echo disabled** on both devices.
List names (listing does not open any ports):

```sh
python3 tools/usb_midi_bridge.py list
```

Select four exact names from that list (quote spaces). Example placeholders:
A = FM-1, B = LittleSeed; select A as the sole clock source, or use
`--clock-source b` or `--clock-source none`.

```sh
python3 tools/usb_midi_bridge.py route --a-in "FM1 input" --a-out "FM1 output" --b-in "LittleSeed input" --b-out "LittleSeed output" --clock-source a --thru-disabled
```

No port is selected automatically, and duplicate or ambiguous names are rejected.
No device is opened unless the route and all four names are explicitly selected.
Only the opposite output receives a channel-voice message. Clock (F8),
Start/Continue/Stop (FA/FB/FC) come solely from the selected source, with no
tempo generation. This uses normal MIDI note/CC/program/pressure/bend messages,
not a proprietary command envelope. SysEx, active sensing and remaining system
messages are not forwarded. Use dedicated routing channels and do not route this
bridge back through a DAW or second link.

The optional bounded 20 ms byte-identical echo guard is best effort; it may
suppress a genuinely identical simultaneous note/CC from the other player.
It cannot detect delayed or transformed feedback. Disable device Thru and any
external routing loop before arming, even if the guard is present. For testing,
verify a single note, release, a CC, and clock/transport in both directions with
one clock leader. Check the FM-1 MIDI Monitor and verify tempo by ear/device.

Ctrl+C stops the bridge. A reported port error, closure or disappearing port name
stops both routes without reconnecting. If the selected leader's Start or
Continue reached the output API without a subsequent accepted Stop, shutdown
first attempts one Stop (FC) on the follower output. Clock alone never arms
this cleanup. A failed Stop is reported and does not cancel other releases.
Confirm Stop locally before rearming, since the USB write cannot prove delivery.
Shutdown also attempts targeted
note-offs and pedal releases for each source's tracked active keys and sustain
channels; it does not broadcast an all-channel panic. Hardware disconnection
can prevent delivery, some backends may fail to detect disconnection, and
repeated note-on messages for the same channel/key are tracked as one active key.
If a note hangs, use the instrument's local panic/reset notes before reconnecting.
No physical qualification has been performed; this is not a release.
