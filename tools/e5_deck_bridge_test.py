#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Offline LINK-to-Radio B proof; no real MIDI profile or device transport."""
import argparse
from collections import deque
from pathlib import Path
import struct
import sys
from types import SimpleNamespace

from e5_link_session_host import LinkSession

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "labs" / "radio-ab"))
from radio_ab import BLOCK_BYTES, CAPACITY, FRAMES, Mixer, PRIME


class VirtualB:
    """Threadless fixture for a local opt-in and a virtual ±1 encoder."""

    def __init__(self):
        self.link = LinkSession()
        self.gain = 0
        self.armed = False

    def pair(self, *, opted_in):
        ready = self.link.hello(1, 0, ["control", "state"], paired=opted_in)
        if ready["status"] == "READY":
            self.gain = 0
            self.armed = False
        return ready

    def arm_local(self, session):
        state = self.link.sync(session)
        if state["status"] == "STATE":
            self.armed = True
            self.gain = state["value"]
        return state

    def lose(self):
        self.link.clear()
        self.armed = False
        self.gain = 0

    def advance(self, elapsed):
        self.link.advance(elapsed)
        if self.link.session is None:
            self.lose()

    def encoder(self, session, sequence, delta):
        if not self.armed:
            return {"status": "DISARMED"}
        state = self.link.control(session, sequence, "deckB.gain", delta)
        if state["status"] == "STATE":
            self.gain = state["value"]
        elif state["status"] == "STATE_REQUIRED":
            self.armed = False
            self.gain = 0
        return state


def pcm(left, right):
    return struct.pack("<hh", left, right) * FRAMES


def owner():
    return SimpleNamespace(queue=deque(maxlen=CAPACITY), finished=False)


def self_test():
    link, mix, isolated_a = VirtualB(), Mixer(), Mixer()
    a, b, reference_a = owner(), owner(), owner()
    a_track, b_track = pcm(12000, -8000), pcm(-4000, 16000)
    output, reference = bytearray(BLOCK_BYTES), bytearray(BLOCK_BYTES)

    def block():
        for deck, frame in ((a, a_track), (b, b_track), (reference_a, a_track)):
            deck.queue.extend([frame] * max(0, PRIME - len(deck.queue)))
        assert mix.render((a, b), .5, (1, link.gain), output, FRAMES)
        assert isolated_a.render((reference_a, None), .5, (1, 0), reference, FRAMES)
        assert list(a.queue) == list(reference_a.queue)
        return bytes(output), bytes(reference)

    def total(gain):
        return pcm(1500 - int(500 * gain), -1000 + int(2000 * gain))

    assert link.pair(opted_in=False)["status"] == "PAIRING_REQUIRED"
    token = link.pair(opted_in=True)["session"]
    assert link.encoder(token, 1, 1)["status"] == "DISARMED"
    block()
    assert block() == (pcm(1500, -1000), pcm(1500, -1000))
    assert link.arm_local(token)["status"] == "STATE"
    assert link.encoder(token, 1, 1)["value"] == 9/16
    assert link.encoder(token, 1, -1)["status"] == "DUPLICATE"
    block()  # settle the mixer's gain ramp
    assert block() == (total(9/16), pcm(1500, -1000))
    assert link.encoder(token, 3, 1)["status"] == "STATE_REQUIRED"
    block()
    assert block() == (pcm(1500, -1000), pcm(1500, -1000))
    assert link.arm_local(token)["status"] == "STATE_REQUIRED"
    fresh = link.pair(opted_in=True)["session"]
    assert link.gain == 0 and fresh != token
    assert link.encoder(fresh, 1, -1)["status"] == "DISARMED"
    assert link.arm_local(fresh)["status"] == "STATE"
    assert link.encoder(token, 2, -1)["status"] == "SESSION_UNKNOWN"
    assert link.encoder(fresh, 1, -1)["value"] == .5
    block()
    assert block() == (total(.5), pcm(1500, -1000))
    link.advance(link.link.timeout_ms)
    assert link.encoder(fresh, 2, -1)["status"] == "DISARMED"
    block()
    assert block() == (pcm(1500, -1000), pcm(1500, -1000))
    assert link.arm_local(fresh)["status"] == "SESSION_UNKNOWN"
    print("E5 host Bridge: Deck A PCM exact; B gated by LINK, gap and timeout.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true", required=True)
    parser.parse_args()
    if not __debug__:
        parser.error("Run without Python optimization")
    self_test()
