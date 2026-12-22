#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Offline E5 LINK semantic model, not a transport, SDK, or firmware feature."""

import argparse


class LinkSession:
    """Single FM-1 authority; integer gain sixteenths, linear in the model.

    There is no queue: the peer must observe back-pressure and explicitly
    negotiate again after a sequence gap. No MIDI, audio or device access.
    """

    def __init__(self, timeout_ms=1000):
        if type(timeout_ms) is not int or timeout_ms <= 0:
            raise ValueError("positive timeout required")
        self.timeout_ms = timeout_ms
        self.now = 0
        self.generation = 0
        self.session = None
        self.ack = 0
        self.gain = 8
        self.deadline = 0
        self.synced = False
        self.gap = False

    def clear(self):
        self.session = None
        self.synced = self.gap = False
        self.deadline = 0

    def advance(self, millis):
        if type(millis) is not int or millis < 0:
            raise ValueError("nonnegative integer milliseconds required")
        self.now += millis
        if self.session is not None and self.now >= self.deadline:
            self.clear()

    def hello(self, major, minor, capabilities, *, paired):
        if paired is not True:
            return {"status": "PAIRING_REQUIRED"}
        if type(major) is not int or type(minor) is not int or not 0 <= minor <= 255:
            return {"status": "INVALID"}
        if major != 1:
            return {"status": "VERSION_UNSUPPORTED"}
        if (not isinstance(capabilities, (tuple, list)) or len(capabilities) > 8
                or any(type(cap) is not str or not 1 <= len(cap) <= 32 for cap in capabilities)):
            return {"status": "INVALID"}
        common = tuple(cap for cap in ("control", "state") if cap in capabilities)
        if common != ("control", "state"):
            return {"status": "CAPABILITIES_UNSUPPORTED"}
        self.clear()
        self.generation += 1
        self.session = f"s{self.generation}"
        self.ack = 0
        self.deadline = self.now + self.timeout_ms
        return {"status": "READY", "session": self.session, "major": 1, "minor": 0,
                "capabilities": common, "clockOwner": "fm1", "audioRoute": "usb-in"}

    def state(self, status):
        return {"status": status, "session": self.session, "ack": self.ack,
                "target": "deckB.gain", "value": self.gain / 16}

    def sync(self, session):
        """Supply a full authoritative snapshot before any remote controls."""
        if self.session is None or session != self.session:
            return {"status": "SESSION_UNKNOWN"}
        if self.gap:
            return self.state("STATE_REQUIRED")
        self.synced = True
        return self.state("STATE")

    def heartbeat(self, session):
        if self.session is None or session != self.session:
            return {"status": "SESSION_UNKNOWN"}
        if self.gap:
            return self.state("STATE_REQUIRED")
        self.deadline = self.now + self.timeout_ms
        return {"status": "ALIVE"}

    def control(self, session, seq, target, delta):
        if self.session is None or session != self.session:
            return {"status": "SESSION_UNKNOWN"}
        if (type(seq) is not int or not 1 <= seq <= 0xffffffff or
                target != "deckB.gain" or type(delta) is not int or delta not in (-1, 1)):
            return {"status": "INVALID"}
        if self.gap or not self.synced:
            return self.state("STATE_REQUIRED")
        if seq <= self.ack:
            return self.state("DUPLICATE" if seq == self.ack else "STALE")
        if seq != self.ack + 1:
            self.gap = True
            return self.state("STATE_REQUIRED")
        self.gain = min(16, max(0, self.gain + delta))
        self.ack = seq
        return self.state("STATE")


def self_test():
    if not __debug__:
        raise RuntimeError("run self-test without Python optimization")
    link = LinkSession()
    caps = ("control", "state", "future")
    assert link.hello(1, 0, caps, paired=False)["status"] == "PAIRING_REQUIRED"
    assert link.hello(2, 0, caps, paired=True)["status"] == "VERSION_UNSUPPORTED"
    assert link.hello(1, 0, ("control",), paired=True)["status"] == "CAPABILITIES_UNSUPPORTED"
    assert link.session is None and link.gain == 8
    ready = link.hello(1, 3, caps, paired=True)
    s = ready["session"]
    assert ready == {"status": "READY", "session": s, "major": 1, "minor": 0,
                     "capabilities": ("control", "state"), "clockOwner": "fm1",
                     "audioRoute": "usb-in"}
    assert link.control(s, 1, "deckB.gain", 1)["status"] == "STATE_REQUIRED"
    assert link.sync(s)["value"] == 0.5
    first = link.control(s, 1, "deckB.gain", 1)
    assert first["ack"] == 1 and first["value"] == 9/16
    repeat = link.control(s, 1, "deckB.gain", -1)
    assert repeat == dict(first, status="DUPLICATE")  # conflicting retry never reapplies
    for seq, target, delta in [(True, "deckB.gain", 1), (2, "REC", 1), (2, "PLAY", 1),
                               (2, "deckB.gain", 2), (0, "deckB.gain", 1)]:
        assert link.control(s, seq, target, delta)["status"] == "INVALID"
    assert link.control(s, 2, "deckB.gain", -1)["value"] == 0.5
    assert link.control(s, 1, "deckB.gain", -1)["status"] == "STALE"
    assert link.control(s, 4, "deckB.gain", -1)["status"] == "STATE_REQUIRED"
    assert link.control(s, 3, "deckB.gain", -1)["status"] == "STATE_REQUIRED"
    assert link.sync(s) == {"status": "STATE_REQUIRED", "session": s, "ack": 2,
                            "target": "deckB.gain", "value": 0.5}
    assert link.gain == 8
    s2 = link.hello(1, 0, caps, paired=True)["session"]
    assert s2 != s and link.control(s, 3, "deckB.gain", -1)["status"] == "SESSION_UNKNOWN"
    assert link.sync(s2)["ack"] == 0
    for i in range(1, 21):
        assert link.control(s2, i, "deckB.gain", 1)["value"] == min(16, 8+i)/16
    for i in range(21, 41):
        assert link.control(s2, i, "deckB.gain", -1)["value"] == max(0, 36-i)/16
    link.advance(999)
    assert link.heartbeat(s2)["status"] == "ALIVE"
    link.advance(999)
    assert link.control(s2, 41, "deckB.gain", 1)["value"] == 1/16
    link.advance(1)
    assert link.session is None and link.gain == 1
    assert link.heartbeat(s2)["status"] == "SESSION_UNKNOWN"
    assert link.control(s2, 42, "deckB.gain", 1)["status"] == "SESSION_UNKNOWN"
    print("PASS: version/capabilities, snapshot, retry, stale/gap, bounds, expiry, and local state")
    print("Host model only: no wire format, SysEx, audio/device I/O, or physical timing tested.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true", required=True)
    parser.parse_args()
    self_test()
