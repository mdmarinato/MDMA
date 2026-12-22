#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""One-way MDMA LINK translator. No audio, SysEx, device pairing or port auto-selection."""
import argparse
from contextlib import ExitStack
import time


UP, DOWN = [0xbf, 20, 1], [0xbf, 20, 127]


class Translator:
    def __init__(self, encoder=None, learn_cc=None):
        if (encoder is None) == (learn_cc is None):
            raise ValueError("select exactly one destination")
        if encoder is not None and encoder not in range(7):
            raise ValueError("encoder must be 0..6")
        if learn_cc is not None and learn_cc not in range(1, 32):
            raise ValueError("use an unassigned Learn CC in 1..31")
        self.encoder = encoder
        self.learn_cc = learn_cc
        self.level = 0

    def translate(self, message):
        if message == UP:
            step = 1
        elif message == DOWN:
            step = -1
        else:
            return None
        if self.encoder is not None:
            return [0xb0, 16 + self.encoder, 64 + step]
        # MDJ Deck B Learn, absolute fader. Start with the physical deck muted.
        new = min(127, max(0, self.level + step))
        if self.level == new:
            return None
        self.level = new
        return [0xb1, self.learn_cc, new]


def index(port, name):
    names = port.get_ports()
    if names.count(name) != 1:
        raise ValueError(f"port missing or ambiguous: {name!r}")
    return names.index(name)


def pump(source, sink, mapper):
    # Coalesce a burst into the last valid sign. Never replay a stalled queue.
    packet = None
    for _ in range(256):
        item = source.get_message()
        if item is None:
            if packet is not None:
                out = mapper.translate(packet)
                if out is not None:
                    sink.send_message(out)
            return
        if item[0] in (UP, DOWN):
            packet = item[0]
    raise RuntimeError("MIDI overflow, rearm manually")


def run(source, sink, args):
    if not args.input or not args.output or args.input == args.output:
        raise ValueError("two distinct named ports required")
    mapper = Translator(args.sampler_encoder, args.mdj_cc)
    si, so = index(source, args.input), index(sink, args.output)
    with ExitStack() as stack:
        sink.open_port(so)
        stack.callback(sink.close_port)
        source.open_port(si)
        stack.callback(source.close_port)
        print("LINK ready. Arm K3 now. Ctrl+C stops translation, not playback.", flush=True)
        checked = time.monotonic()
        while True:
            if time.monotonic() - checked >= 0.2:
                if index(source, args.input) != si or index(sink, args.output) != so:
                    raise RuntimeError("port changed, rearm manually")
                checked = time.monotonic()
            pump(source, sink, mapper)
            time.sleep(.001)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    mode = p.add_mutually_exclusive_group(required=True)
    mode.add_argument("--list", action="store_true")
    mode.add_argument("--sampler-encoder", type=int, choices=range(7))
    mode.add_argument("--mdj-cc", type=int, metavar="1..31")
    p.add_argument("--input")
    p.add_argument("--output")
    args = p.parse_args()
    try:
        import rtmidi
        source, sink = rtmidi.MidiIn(), rtmidi.MidiOut()
        if args.list:
            print("IN", source.get_ports())
            print("OUT", sink.get_ports())
        else:
            run(source, sink, args)
    except KeyboardInterrupt:
        pass
    except (ImportError, RuntimeError, ValueError, OSError) as exc:
        p.error(str(exc))


if __name__ == "__main__":
    main()
