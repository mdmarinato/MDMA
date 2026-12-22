#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Offline RETRO model: bounded stereo PCM16 ring and explicit take publication."""
import argparse
from hashlib import sha256
import struct


FRAME_BYTES = 4
MAX_CAPACITY = 441000  # fixture limit only; no FM-1 capacity or timing claim


class Retro:
    def __init__(self, capacity):
        if type(capacity) is not int or not 0 < capacity <= MAX_CAPACITY:
            raise ValueError("invalid frame capacity")
        self._capacity = capacity
        self._ring = bytearray(capacity * FRAME_BYTES)
        self._next = 0
        self._size = 0
        self._candidate = None
        self._ready = False
        self._published = None

    @property
    def published(self):
        return self._published

    def feed(self, pcm):
        if type(pcm) is not bytes or len(pcm) % FRAME_BYTES:
            raise ValueError("expected complete stereo PCM16 frames")
        n = len(pcm) // FRAME_BYTES
        if n >= self._capacity:
            self._ring[:] = pcm[-len(self._ring):]
            self._next = 0
            self._size = self._capacity
            return
        first = min(n, self._capacity - self._next)
        offset = self._next * FRAME_BYTES
        split = first * FRAME_BYTES
        self._ring[offset:offset + split] = pcm[:split]
        self._ring[:(n - first) * FRAME_BYTES] = pcm[split:]
        self._next = (self._next + n) % self._capacity
        self._size = min(self._capacity, self._size + n)

    def prepare(self, frames):
        if self._candidate is not None:
            raise ValueError("cancel or publish the existing candidate first")
        if type(frames) is not int or not 0 < frames <= self._size:
            raise ValueError("insufficient recent audio")
        start = (self._next - frames) % self._capacity
        first = min(frames, self._capacity - start)
        self._candidate = bytes(self._ring[start * FRAME_BYTES:(start + first) * FRAME_BYTES]
                                + self._ring[:(frames - first) * FRAME_BYTES])
        self._ready = False

    def mark_ready(self):
        if self._candidate is None:
            return False
        self._ready = True
        return True

    def publish(self):
        if not self._ready:
            return False
        self._published = self._candidate
        self.cancel()
        return True

    def cancel(self):
        self._candidate = None
        self._ready = False

    def lose_input(self):
        """Discard the unpublished take and invalidate the disconnected history."""
        self.cancel()
        self._next = self._size = 0


def check(condition, reason):
    if not condition:
        raise AssertionError(reason)


def pcm(*frames):
    return b"".join(struct.pack("<hh", x, -2 * x) for x in frames)


def self_test():
    cases = 0
    for capacity in range(1, 7):
        for first in range(9):
            for second in range(9):
                model = Retro(capacity)
                model.feed(pcm(*range(first)))
                model.feed(pcm(*range(first, first + second)))
                expected = tuple(range(first + second))[-capacity:]
                for n in range(1, len(expected) + 1):
                    model.prepare(n)
                    check(model.mark_ready() and model.publish()
                          and model.published == pcm(*expected[-n:]),
                          "ring does not match contiguous stereo history")
                    cases += 1
    print(f"PASS: {cases} deterministic bounded-ring snapshots")
    r = Retro(5)
    r.feed(pcm(1, 2, 3))
    r.feed(pcm(4, 5, 6))            # first rollover
    r.feed(pcm(7, 8, 9))            # wrapped capture now starts near ring end
    r.prepare(5)
    check(r.published is None and not r.publish(), "prepared take published early")
    r.feed(pcm(10, 11, 12, 13, 14, 15, 16))  # candidate must not alias overwritten ring
    check(r.mark_ready() and r.published is None, "ready state published early")
    check(r.publish() and r.published == pcm(5, 6, 7, 8, 9), "wrapped stereo take differs")
    a = r.published

    r.prepare(3)
    r.cancel()
    check(not r.mark_ready() and not r.publish() and r.published == a,
          "cancel changed the published take")
    r.prepare(5)
    r.lose_input()
    check(not r.mark_ready() and not r.publish() and r.published == a,
          "input loss changed the published take")
    try:
        r.prepare(1)
    except ValueError:
        pass
    else:
        raise AssertionError("lost input history remained available")

    r.feed(pcm(17, 18))
    try:
        r.feed(b"\x00")
    except ValueError:
        pass
    else:
        raise AssertionError("partial PCM accepted")
    r.prepare(2)
    check(r.mark_ready(), "candidate did not become ready")
    r.lose_input()
    check(not r.publish() and r.published == a, "ready but unpublished take survived loss")

    r.feed(pcm(19, 20, 21))
    r.prepare(2)
    check(r.mark_ready() and r.published == a, "B replaced A before explicit publish")
    check(r.publish() and r.published == pcm(20, 21), "replacement PCM differs")
    check(not r.publish(), "publication applied twice")
    print(f"PASS: wrap, explicit publish, cancel/loss, stable stereo A ({sha256(a).hexdigest()})")
    print(f"PASS: explicit B replacement ({sha256(r.published).hexdigest()}); host model only")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true", help="run the default offline proof")
    parser.parse_args()
    self_test()
