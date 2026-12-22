# Experimental R0 USB AUX routing proof

This optional host tool is not an FM-1 firmware patch, a serial insert, or a
plugin host. It sends an attenuated R0 copy (-12 dB) to the FM-1 USB return.
That copy can sum with local dry sound; this tool does not compensate the
round-trip delay. No live Windows/device tests have been performed.

Build the original wrapper plus the reviewed GPL-3.0-only core, with paths
relative to `labs/remote-dsp/adapter`:

```sh
cc -std=c11 -O2 -Wall -Wextra -Werror -fPIC -shared -I../core/include \
  adapter_core.c ../core/src/remote_dsp.c -o bridge.so
python3 bridge.py --library ./bridge.so offline
```

The offline mode uses synthetic opposite-polarity stereo and never imports
sounddevice. Windows GCC/MinGW can build the same shared library as
`bridge.dll` using `gcc -shared` (omit `-fPIC`). This is a source recipe,
not a verified Windows binary.

For a future approved bench session, install Python sounddevice separately.
Run `python -m sounddevice` to find the two distinct FM-1 Windows WASAPI
endpoint indices. On the FM-1 choose SYNTH for capture, leave USB playback at
zero initially, and turn off USB sampling, Bluetooth retransmission and
every OS/DAW loopback or monitor route. Confirm capture and return physical
destinations yourself: IDs can change and names alone do not identify the
wiring. Use low hardware volume.

```text
python bridge.py --library ./bridge.dll aux --capture INPUT_ID --return-device OUTPUT_ID --ack CAP_SYNTH_TO_USB_AUX_NO_LOOPBACK
```

The process requests exclusive 44.1 kHz, two-channel PCM16 with 256-frame
blocks; it will not retry or fall back to another endpoint or format. Start
with USB playback muted, raise it deliberately after verifying routing, and
mute it again before Ctrl+C. On XRUN, format/processing failure or stream loss
the host stops, with no automatic reconnect or resume. Start again only after
rechecking device IDs and hardware routing. The first eight callbacks return
zeros while the gain ramp settles. Device/driver buffering means a host stop
does not guarantee instantaneous acoustic silence; the FM-1 mute is the
independent cutoff. The pre-return FM-1 USB capture tap helps prevent feedback
only when the selected capture endpoint really is the FM-1 SYNTH send and
there are no other loopbacks.

## RC integration

`make rc-host` (repository root) runs the core, the AUX adapter's offline
callback checks and the Labs fixtures. CMake builds the same DLL/shared
library as `mdma_remote_dsp` with no PortAudio dependency in the C core.
Only the optional live Python mode needs SoundDevice. Use a library built
from these sources; never point `--library` at an untrusted binary.

The RC firmware optionally hands K1 in **Advanced → USB Audio** to the AUX
host: turn K3 clockwise to arm and counterclockwise to disarm. K1 no longer
changes the local playback level while armed; K2 stays the recording source.
The host can explicitly add `--midi-input "exact FM-1 MIDI input name"`
(using the optional Mido port backend). Its loop accepts only channel 16
CC20 values 1 / 127, ramps the return level and never exceeds −12 dB. Use a
known development route and keep USB playback muted until you have checked
that the recording tap carries the local synth, never the AUX return.
No automatic endpoint selection, reconnection or post-fault restart. This
optional live path is not yet tested with Windows, a DAW or the FM-1.

The owner authorized only the R0 C core for distribution under
GPL-3.0-only. Original archive SHA-256:
`90d16a0f36151c9399fd3df90c8e3da433041d5e899b75d730441e72973756ec`.
Imported `remote_dsp.h` (`171a4171c8dcdb12b76ece5f90903507f88353b9c46ea2a2c52ffc19312bca35`)
and `remote_dsp.c` (`b4795b5d57389504d6c2a48d539490c9e1458c5cf906786e8eda8b7d680edec0`),
with only SPDX headers added to those files. The adapter, core test, docs,
CMake and Labs fixtures were authored here. No private plan, scripts, WAVs,
results, installers or archive object were imported. `rdsp_latency_frames()`
is internal processing delay, not a USB or DAW latency measurement.

The MIDI inbox stays closed during the prime, discards received detents older
than 100 ms and clears on audio failure or stop. This is not a MIDI hotplug
detector and cannot identify an OS-replayed packet received as new. If the
controller or endpoint is unplugged, stop and explicitly recheck routing
before reopening. The firmware-side K3 arm is session-only and separate.
