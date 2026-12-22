# SPDX-License-Identifier: GPL-3.0-only
"""Experimental 44.1 kHz PCM16 AUX demonstrator; no device defaults."""
import argparse
import ctypes
from collections import deque
from pathlib import Path
import struct
import sys
import time

RATE, FRAMES, CHANNELS, PRIME_BLOCKS = 44100, 256, 2, 8
BLOCK_BYTES = FRAMES * CHANNELS * 2
ACK = "CAP_SYNTH_TO_USB_AUX_NO_LOOPBACK"
CC_MAX_AGE_NS = 100_000_000


class Core:
    def __init__(self, library):
        if sys.byteorder != "little":
            raise RuntimeError("Only little-endian PCM16 hosts are supported.")
        lib = self.lib = ctypes.CDLL(str(Path(library).resolve(strict=True)))
        lib.rdsp_bridge_open.argtypes = ()
        lib.rdsp_bridge_open.restype = ctypes.c_void_p
        lib.rdsp_bridge_process.argtypes = (
            ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint32)
        lib.rdsp_bridge_process.restype = ctypes.c_int
        lib.rdsp_bridge_trim.argtypes = (ctypes.c_void_p, ctypes.c_uint32)
        lib.rdsp_bridge_trim.restype = ctypes.c_int
        lib.rdsp_bridge_close.argtypes = (ctypes.c_void_p,)
        lib.rdsp_bridge_close.restype = None
        self.handle = lib.rdsp_bridge_open()
        if not self.handle:
            raise RuntimeError("Could not initialize the R0 core.")

    def process(self, source, destination):
        # Only called by one owner: either the callback or the offline test.
        x = ctypes.c_char.from_buffer(source)
        y = ctypes.c_char.from_buffer(destination)
        return self.lib.rdsp_bridge_process(self.handle, ctypes.byref(x),
                                           ctypes.byref(y), FRAMES)

    def trim(self, steps):
        return self.lib.rdsp_bridge_trim(self.handle, steps)

    def close(self):
        if self.handle:
            self.lib.rdsp_bridge_close(self.handle)
            self.handle = None


class Bridge:
    def __init__(self, core, clock=time.monotonic_ns):
        self.core = core
        self.clock = clock
        self.remaining = PRIME_BLOCKS
        self.accept_midi = False
        self.fault = None
        self.silence = bytearray(BLOCK_BYTES)
        self.scratch = bytearray(BLOCK_BYTES)
        # One recent detent. CPython deque append/popleft are atomic; the
        # MIDI callback never calls into the DSP context or emits MIDI.
        self.detents = deque(maxlen=1)
        self.gain_steps = 16

    def receive_cc(self, message):
        if not self.accept_midi:
            return
        if message == [0xBF, 20, 1]:
            self.detents.append((self.clock(), 1))
        elif message == [0xBF, 20, 127]:
            self.detents.append((self.clock(), -1))

    def stop(self):
        self.accept_midi = False
        self.detents.clear()

    def render(self, source, destination, frames, xrun=False):
        if len(destination) != BLOCK_BYTES:
            # Never leave an output buffer with unspecified contents.
            destination[:] = bytes(len(destination))
            self.fault = self.fault or "Unexpected output buffer size"
            self.stop()
            return False
        destination[:] = self.silence
        if self.fault:
            return False
        if xrun or frames != FRAMES or len(source) != BLOCK_BYTES:
            self.fault = "Audio XRUN" if xrun else "Unexpected PCM block format"
            self.stop()
            return False
        try:
            try:
                arrived, delta = self.detents.popleft()
            except IndexError:
                arrived, delta = 0, 0
            if self.accept_midi and delta and 0 <= self.clock() - arrived < CC_MAX_AGE_NS:
                self.gain_steps = max(0, min(16, self.gain_steps + delta))
                if self.core.trim(self.gain_steps) != 0:
                    raise RuntimeError("R0 trim rejected")
            if self.remaining:
                # Advance the trim ramp without ever forwarding capture.
                result = self.core.process(self.silence, self.scratch)
                self.remaining -= 1
            else:
                result = self.core.process(source, destination)
            if result == 0:
                self.accept_midi = self.remaining == 0
                return True
        except Exception:
            pass
        self.fault = "R0 processing or PCM buffer failed"
        self.stop()
        destination[:] = self.silence
        return False


def offline(core):
    if not __debug__:
        raise RuntimeError("Run the offline assertions without Python optimization.")
    now = 0
    bridge = Bridge(core, lambda: now)
    marker = struct.pack("<hh", 12000, -4000)
    capture = bytearray(marker * FRAMES)
    output = bytearray(BLOCK_BYTES)
    for _ in range(PRIME_BLOCKS):
        bridge.receive_cc([0xBF, 20, 127])
        assert bridge.render(capture, output, FRAMES) and not any(output)
    assert bridge.render(capture, output, FRAMES)
    assert output == struct.pack("<hh", 3000, -1000) * FRAMES
    assert capture == marker * FRAMES
    bridge.receive_cc([0xBE, 20, 127])
    bridge.receive_cc([0xBF, 20, 127])
    now += CC_MAX_AGE_NS
    assert bridge.render(capture, output, FRAMES)
    assert output == struct.pack("<hh", 3000, -1000) * FRAMES
    bridge.receive_cc([0xBF, 20, 127])
    for _ in range(3):
        assert bridge.render(capture, output, FRAMES)
    assert output == struct.pack("<hh", 2813, -938) * FRAMES
    assert capture == marker * FRAMES
    assert not bridge.render(capture, output, FRAMES, xrun=True)
    assert not any(output) and bridge.fault == "Audio XRUN"
    bridge.receive_cc([0xBF, 20, 127])
    assert not bridge.detents
    assert not bridge.render(capture, output, FRAMES) and not any(output)
    bad = Bridge(core)
    output[:] = capture
    assert not bad.render(capture, output, FRAMES - 1) and not any(output)
    print("Offline AUX: silent prime, stereo CC20 trim, pre-start/expired CC ignored, zero on format/XRUN, no restart.")


def live(core, args):
    # Importing sounddevice may initialize PortAudio; do it only after opt-in.
    import sounddevice as sd

    capture = sd.query_devices(args.capture)
    monitor = sd.query_devices(args.return_device)
    if capture["hostapi"] != monitor["hostapi"]:
        raise RuntimeError("Choose input and output under the same host API.")
    if sd.query_hostapis(capture["hostapi"])["name"] != "Windows WASAPI":
        raise RuntimeError("This experimental CLI only enables Windows WASAPI.")
    wasapi = (sd.WasapiSettings(exclusive=True), sd.WasapiSettings(exclusive=True))
    sd.check_input_settings(device=args.capture, channels=CHANNELS,
                            dtype="int16", samplerate=RATE, extra_settings=wasapi[0])
    sd.check_output_settings(device=args.return_device, channels=CHANNELS,
                             dtype="int16", samplerate=RATE, extra_settings=wasapi[1])
    print(f"AUX capture [{args.capture}] {capture['name']} -> "
          f"return [{args.return_device}] {monitor['name']}; keep hardware monitor low.")
    bridge = Bridge(core)

    def callback(source, destination, frames, timestamp, status):
        del timestamp
        if not bridge.render(source, destination, frames, bool(status)):
            raise sd.CallbackAbort

    # Request exclusive hardware endpoints; do not fall back to shared mode.
    stream = sd.RawStream(device=(args.capture, args.return_device), samplerate=RATE,
                          channels=(CHANNELS, CHANNELS), dtype=("int16", "int16"),
                          blocksize=FRAMES, extra_settings=wasapi, callback=callback)
    midi_input = None
    try:
        if stream.samplerate != RATE or stream.blocksize != FRAMES:
            raise RuntimeError("Host did not open the required audio format.")
        if args.midi_input is not None:
            import mido
            if args.midi_input not in mido.get_input_names():
                raise RuntimeError("Explicit MIDI input was not found.")
            midi_input = mido.open_input(args.midi_input,
                                         callback=lambda msg: bridge.receive_cc(msg.bytes()))
        stream.start()
        while stream.active:
            time.sleep(0.02)
        if bridge.fault:
            raise RuntimeError(f"{bridge.fault}; stream stopped. Restart explicitly.")
        raise RuntimeError("Stream stopped. Restart explicitly.")
    except KeyboardInterrupt:
        pass
    finally:
        bridge.stop()
        try:
            stream.abort()
        finally:
            try:
                stream.close()
            finally:
                if midi_input is not None:
                    midi_input.close()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--library", required=True, help="built adapter DLL/shared library")
    sub = parser.add_subparsers(dest="mode", required=True)
    sub.add_parser("offline", help="no SoundDevice import or endpoint access")
    aux = sub.add_parser("aux", help="experimental Windows WASAPI, not a serial insert")
    aux.add_argument("--capture", type=int, required=True, help="explicit FM-1 capture index")
    aux.add_argument("--return-device", type=int, required=True, help="explicit FM-1 output index")
    aux.add_argument("--ack", required=True, help=f"required exact routing acknowledgment: {ACK}")
    aux.add_argument("--midi-input", help="optional exact FM-1 MIDI input name; no default or output")
    args = parser.parse_args()
    if args.mode == "aux" and (args.ack != ACK or min(args.capture, args.return_device) < 0
                               or args.capture == args.return_device):
        parser.error("AUX requires distinct nonnegative capture and return IDs and the routing acknowledgment.")
    try:
        core = Core(args.library)
        try:
            offline(core) if args.mode == "offline" else live(core, args)
        finally:
            core.close()
    except Exception as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
