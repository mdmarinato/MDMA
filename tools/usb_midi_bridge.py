#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Optional two-device USB-MIDI host bridge. No ports open by default."""
import argparse
from collections import deque
from contextlib import ExitStack
from itertools import islice
import json
import sys
import time

SIDES = ("a", "b")
CLOCK = (0xF8, 0xFA, 0xFB, 0xFC)
ECHO_SECONDS = 0.020
ECHO_LIMIT = 128


def other(side):
    return "b" if side == "a" else "a"


def validate(message):
    if not message:
        return False
    status = message[0]
    if status in CLOCK:
        return len(message) == 1
    if 0x80 <= status < 0xF0:
        size = 2 if status >> 4 in (0xC, 0xD) else 3
        return len(message) == size and all(0 <= v < 128 for v in message[1:])
    return False


class Router:
    """Bounded one-hop router; send(side, MIDI bytes) selects only the peer."""
    def __init__(self, clock_source, send, clock=time.monotonic):
        if clock_source not in (*SIDES, "none"):
            raise ValueError("select exactly one clock source or none")
        self.clock_source = clock_source
        self.send = send
        self.clock = clock
        self.notes = {side: set() for side in SIDES}
        self.sustain = {side: set() for side in SIDES}
        self.echo = {side: deque(maxlen=ECHO_LIMIT) for side in SIDES}
        self.transport_running = False
        self.closed = False

    def handle(self, source, data):
        if self.closed or source not in SIDES or not validate(data):
            return False
        data = bytes(data)
        if data[0] in CLOCK:
            if source != self.clock_source:
                return False
        else:
            # Best-effort suppression of immediate byte-identical hardware Thru.
            # Arbitrary delayed/rewritten loops cannot be detected from MIDI bytes.
            now = self.clock()
            pending = self.echo[source]
            while pending and now - pending[0][0] > ECHO_SECONDS:
                pending.popleft()
            for recorded in pending:
                if recorded[1] == data:
                    pending.remove(recorded)
                    return False
        dest = other(source)
        self.send(dest, data)
        # A failed send does not establish a new transport state. In
        # particular, a failed FC leaves cleanup responsible for Stop.
        if data[0] in (0xFA, 0xFB, 0xFC):
            self.transport_running = data[0] != 0xFC
        elif data[0] not in CLOCK:
            self.echo[dest].append((self.clock(), data))
            status, channel = data[0] >> 4, data[0] & 15
            if status == 9 and data[2]:
                self.notes[source].add((channel, data[1]))
            elif status in (8, 9):
                self.notes[source].discard((channel, data[1]))
            elif status == 11 and data[1] == 64:
                if data[2] >= 64:
                    self.sustain[source].add(channel)
                else:
                    self.sustain[source].discard(channel)
        return True

    def stop(self):
        """Stop the announced transport and release each route independently."""
        self.closed = True
        errors = []
        if self.transport_running:
            self.transport_running = False
            dest = other(self.clock_source)
            try:
                self.send(dest, b"\xfc")
            except Exception as exc:
                errors.append(f"{self.clock_source}->{dest} fc: {exc}")
        for source in SIDES:
            dest = other(source)
            releases = [
                bytes((0xB0 | channel, 64, 0))
                for channel in sorted(self.sustain[source])
            ] + [
                bytes((0x80 | channel, note, 0))
                for channel, note in sorted(self.notes[source])
            ]
            for message in releases:
                try:
                    self.send(dest, message)
                except Exception as exc:
                    errors.append(f"{source}->{dest}: {exc}")
            self.sustain[source].clear()
            self.notes[source].clear()
            self.echo[source].clear()
        return errors


def load_mido():
    try:
        import mido
        return mido
    except ImportError as exc:
        raise RuntimeError("live/list modes require optional mido and python-rtmidi") from exc


def select_ports(mido, args):
    inputs, outputs = mido.get_input_names(), mido.get_output_names()
    selected_in = {"a": args.a_in, "b": args.b_in}
    selected_out = {"a": args.a_out, "b": args.b_out}
    for names, selected, direction in (
        (inputs, selected_in, "input"), (outputs, selected_out, "output")
    ):
        if len(set(selected.values())) != 2:
            raise ValueError(f"select two distinct {direction} ports")
        for name in selected.values():
            if names.count(name) != 1:
                raise ValueError(f"{direction} port name missing or ambiguous: {name!r}")
    return selected_in, selected_out


def live(args):
    mido = load_mido()
    names_in, names_out = select_ports(mido, args)
    with ExitStack() as stack:
        outs = {side: stack.enter_context(mido.open_output(name, autoreset=False))
                for side, name in names_out.items()}
        ins = {side: stack.enter_context(mido.open_input(name))
               for side, name in names_in.items()}
        router = Router(args.clock_source,
                        lambda side, data: outs[side].send(mido.Message.from_bytes(list(data))))
        print("Routing enabled. Ctrl+C stops and releases tracked notes. No reconnect.",
              file=sys.stderr)
        failure = None
        try:
            next_check = time.monotonic()
            while True:
                if time.monotonic() >= next_check:
                    if select_ports(mido, args) != (names_in, names_out):
                        raise RuntimeError("selected MIDI ports changed")
                    next_check = time.monotonic() + 1
                if any(port.closed for port in (*ins.values(), *outs.values())):
                    raise RuntimeError("MIDI port closed")
                for side in SIDES:
                    # Do not let a busy source starve peer processing.
                    for msg in islice(ins[side].iter_pending(), ECHO_LIMIT):
                        router.handle(side, msg.bytes())
                time.sleep(0.002)
        except KeyboardInterrupt:
            pass
        except Exception as exc:
            failure = exc
        finally:
            errors = router.stop()
            for error in errors:
                print(f"Release failed: {error}", file=sys.stderr)
        if failure:
            raise RuntimeError(f"routing stopped: {failure}") from failure
        if errors:
            raise RuntimeError("Stop or release unconfirmed. Stop locally and clear held notes before rearming")


def dry_run(clock_source):
    """No mido import, port discovery, opening, or physical sends."""
    trace = []
    router = Router(clock_source, lambda side, data: trace.append([side, data.hex()]),
                    clock=lambda: 0)
    for side, midi in (
        ("a", "903c40"), ("b", "903c40"),  # B echoes A
        ("b", "913e41"),
        ("a", "fa"), ("b", "fa"),
        ("a", "f8"), ("b", "f8"),
        ("a", "b0407f"),
    ):
        router.handle(side, bytes.fromhex(midi))
    if router.stop():
        raise RuntimeError("virtual releases failed")
    print(json.dumps({"hardware": False, "clock_source": clock_source, "trace": trace}))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_subparsers(dest="mode", required=True)
    mode.add_parser("list", help="list available MIDI ports; does not open them")
    dry = mode.add_parser("dry-run", help="run generated MIDI fixture; no backend needed")
    run = mode.add_parser("route", help="explicitly open and route four selected ports")
    for sub in (dry, run):
        sub.add_argument("--clock-source", choices=(*SIDES, "none"), required=True)
    for side in SIDES:
        for direction in ("in", "out"):
            run.add_argument(f"--{side}-{direction}", required=True)
    run.add_argument("--thru-disabled", required=True, action="store_true",
                     help="confirm device/DAW MIDI Thru/echo is disabled on both routes")
    args = parser.parse_args()
    try:
        if args.mode == "list":
            mido = load_mido()
            print(json.dumps({"input": mido.get_input_names(),
                              "output": mido.get_output_names()}, indent=2))
        elif args.mode == "dry-run":
            dry_run(args.clock_source)
        else:
            live(args)
    except Exception as exc:
        parser.exit(1, f"error: {exc}\n")


if __name__ == "__main__":
    main()
