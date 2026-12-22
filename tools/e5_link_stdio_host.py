#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Experimental local LINK JSON Lines: a model, not a connection to an FM-1."""

import argparse
import json
from pathlib import Path
import re
import subprocess
import sys
import time

from e5_link_session_host import LinkSession

MAX_LINE = 512
MAX_REQUESTS = 4096
FIELDS = {
    "hello": {"major", "minor", "capabilities"},
    "snapshot": {"session"},
    "heartbeat": {"session"},
    "control": {"session", "seq", "target", "delta"},
}


def pairs(items):
    out = {}
    for key, value in items:
        if key in out:
            raise ValueError("duplicate key")
        out[key] = value
    return out


def reject_number(_):
    raise ValueError("integer fields only")


def handle(link, line):
    invalid = {"status": "INVALID"}
    try:
        req = json.loads(line.decode("utf-8"), object_pairs_hook=pairs,
                         parse_float=reject_number, parse_constant=reject_number)
        if type(req) is not dict or type(req.get("op")) is not str:
            return invalid
        op = req.pop("op")
        if op not in FIELDS or req.keys() != FIELDS[op]:
            return invalid
        if op == "hello":
            caps = req["capabilities"]
            if (type(caps) is not list or len(caps) > 8 or
                    any(type(cap) is not str or not re.fullmatch(r"[a-z0-9_-]{1,32}", cap)
                        for cap in caps) or len(caps) != len(set(caps))):
                return invalid
            if type(req["major"]) is not int or not 0 <= req["major"] <= 255:
                return invalid
            ready = link.hello(**req, paired=True)
            if ready["status"] == "READY":
                ready["transport"] = "stdio-model"
                ready["audioRoute"] = "none"
                ready["clockOwner"] = "local-model"
            return ready
        if (type(req["session"]) is not str or
                not re.fullmatch(r"s[1-9][0-9]{0,3}", req["session"])):
            return invalid
        if op == "control":
            if (type(req["seq"]) is not int or not 1 <= req["seq"] <= 0xffffffff or
                    req["target"] != "deckB.gain" or type(req["delta"]) is not int or
                    req["delta"] not in (-1, 1)):
                return invalid
            return link.control(**req)
        if op == "snapshot":
            return link.sync(**req)
        return link.heartbeat(**req)
    except (ValueError, RecursionError):
        return invalid


def serve(timeout_ms):
    link = LinkSession(timeout_ms)
    stamp = time.monotonic_ns() // 1_000_000

    def send(reply):
        print(json.dumps(reply, separators=(",", ":"), allow_nan=False), flush=True)

    try:
        for _ in range(MAX_REQUESTS):
            line = sys.stdin.buffer.readline(MAX_LINE + 1)
            if not line:
                return 0
            if len(line) > MAX_LINE or not line.endswith(b"\n"):
                send({"status": "FRAME_INVALID"})
                return 1
            now = time.monotonic_ns() // 1_000_000
            link.advance(now - stamp)
            stamp = now
            send(handle(link, line))
        send({"status": "LIMIT"})
        return 1
    except BrokenPipeError:
        return 1
    finally:
        link.clear()


def self_test():
    if not __debug__:
        raise RuntimeError("run self-test without Python optimization")
    base = [sys.executable, str(Path(__file__).resolve())]
    declined = subprocess.run(base + ["--serve"], capture_output=True, timeout=5)
    assert declined.returncode == 2 and not declined.stdout
    hello = {"op": "hello", "major": 1, "minor": 0, "capabilities": ["control", "state"]}
    messages = [
        dict(hello, paired=True), {"op": "snapshot", "session": "s1"}, hello,
        {"op": "control", "session": "s1", "seq": 1, "target": "deckB.gain", "delta": 1},
        {"op": "snapshot", "session": "s1"},
    ]

    def control(seq, delta=1, target="deckB.gain"):
        return {"op": "control", "session": "s1", "seq": seq, "target": target, "delta": delta}

    messages += [control(1), control(2), control(1), control(4), control(3),
                 control(3, target="REC"), control(True), hello, control(3),
                 {"op": "snapshot", "session": "s2"}]
    wire = "".join(json.dumps(m) + "\n" for m in messages)
    wire += '{"op":"heartbeat","op":"snapshot","session":"s2"}\n'
    result = subprocess.run(base + ["--serve", "--allow-local-control"], input=wire,
                            text=True, capture_output=True, timeout=5, check=True)
    out = [json.loads(row) for row in result.stdout.splitlines()]
    assert [row["status"] for row in out] == [
        "INVALID", "SESSION_UNKNOWN", "READY", "STATE_REQUIRED", "STATE", "STATE",
        "STATE", "STALE", "STATE_REQUIRED", "STATE_REQUIRED", "INVALID", "INVALID",
        "READY", "SESSION_UNKNOWN", "STATE", "INVALID"]
    assert out[2]["audioRoute"] == "none" and out[4]["value"] == 8/16
    assert out[6]["value"] == out[-2]["value"] == 10/16

    with subprocess.Popen(base + ["--serve", "--allow-local-control", "--timeout-ms", "250"],
                          stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True) as child:
        try:
            child.stdin.write(json.dumps(hello) + "\n")
            child.stdin.flush()
            assert json.loads(child.stdout.readline())["status"] == "READY"
            time.sleep(.35)
            child.stdin.write('{"op":"heartbeat","session":"s1"}\n')
            child.stdin.flush()
            assert json.loads(child.stdout.readline())["status"] == "SESSION_UNKNOWN"
        finally:
            child.stdin.close()
            child.wait(timeout=5)
        assert child.returncode == 0
    oversized = subprocess.run(base + ["--serve", "--allow-local-control"],
                               input=b" " * MAX_LINE + b"\n", capture_output=True, timeout=5)
    assert oversized.returncode == 1 and json.loads(oversized.stdout)["status"] == "FRAME_INVALID"
    print("E5 LINK stdio: opt-in, handshake, gain, stale/gap, expiry and framing passed.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_mutually_exclusive_group(required=True)
    modes.add_argument("--serve", action="store_true")
    modes.add_argument("--self-test", action="store_true")
    parser.add_argument("--allow-local-control", action="store_true",
                        help="grant the process on stdin permission to change the model, not a device")
    parser.add_argument("--timeout-ms", type=int, default=1000)
    args = parser.parse_args()
    if not 100 <= args.timeout_ms <= 60000:
        parser.error("timeout must be 100–60000 ms")
    if args.serve:
        if not args.allow_local_control:
            parser.error("--serve requires --allow-local-control")
        sys.exit(serve(args.timeout_ms))
    self_test()
