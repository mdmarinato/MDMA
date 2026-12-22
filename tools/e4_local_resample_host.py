# SPDX-License-Identifier: GPL-3.0-only
"""Offline E4-LOCAL model; no device, files, monitor or feedback routing."""
import argparse
from enum import Enum, auto


class Source(Enum):
    SYNTH_PRE_RETURN = auto()
    AUX_RETURN = auto()
    LOOPBACK = auto()


FRAME_BYTES = 4  # little-endian stereo PCM16
MAX_FRAMES = 20480 // FRAME_BYTES  # match one bank's byte budget, not its codec
MAX_BLOCK = 256


class Capture:
    def __init__(self):
        self.take = b""
        self._candidate = bytearray()
        self._goal = 0
        self._epoch = None
        self._token = None
        self._serial = 0

    def arm(self, source, epoch, frames):
        if (source is not Source.SYNTH_PRE_RETURN or type(epoch) is not int or
                epoch < 0 or type(frames) is not int or not 1 <= frames <= MAX_FRAMES):
            return False
        self.cancel()
        self._epoch = epoch
        self._goal = frames * FRAME_BYTES
        return True

    def ingest(self, source, epoch, pcm):
        if not self._goal:
            return False
        if (source is not Source.SYNTH_PRE_RETURN or type(epoch) is not int or
                epoch != self._epoch or type(pcm) is not bytes or
                not 0 < len(pcm) <= MAX_BLOCK * FRAME_BYTES or
                len(pcm) % FRAME_BYTES or len(self._candidate) + len(pcm) > self._goal):
            self.cancel()
            return False
        self._candidate.extend(pcm)
        if len(self._candidate) == self._goal:
            self._serial += 1
            self._token = self._serial
        return True

    def ready(self):
        return self._token

    def confirm(self, token):
        if type(token) is not int or self._token is None or token != self._token:
            return False
        self.take = bytes(self._candidate)
        self.cancel()
        return True

    def cancel(self):
        self._candidate.clear()
        self._goal = 0
        self._epoch = self._token = None

    def source_lost(self):
        self.cancel()


def self_test():
    cap = Capture()
    synth = Source.SYNTH_PRE_RETURN
    a = b"\x00\x11\x00\x99" * 2
    b = b"\xff\x81\x01\x41" * 2
    assert not cap.arm(Source.AUX_RETURN, 1, 2)
    assert not cap.arm(Source.LOOPBACK, 1, 2)
    assert not cap.arm(synth, 1, MAX_FRAMES + 1)
    assert cap.arm(synth, 1, 2)
    assert cap.ingest(synth, 1, a[:4]) and cap.ready() is None
    assert not cap.confirm(None) and cap.take == b""
    assert cap.ingest(synth, 1, a[4:]) and cap.confirm(cap.ready()) and cap.take == a
    for origin, epoch, pcm in [(Source.AUX_RETURN, 2, b[4:]),
                               (Source.LOOPBACK, 2, b[4:]),
                               (synth, 3, b[4:]),
                               (synth, 2, b[4:7]),
                               (synth, 2, b)]:
        assert cap.arm(synth, 2, 2) and cap.ingest(synth, 2, b[:4])
        assert not cap.ingest(origin, epoch, pcm)
        assert cap.take == a and cap.ready() is None
    assert cap.arm(synth, 3, 2) and cap.ingest(synth, 3, b)
    stale = cap.ready()
    cap.source_lost()
    assert not cap.confirm(stale) and cap.take == a
    assert cap.arm(synth, 4, 2) and cap.ingest(synth, 4, b)
    assert not cap.confirm(stale) and cap.take == a
    cap.cancel()
    assert cap.take == a and cap.ready() is None
    assert cap.arm(synth, 5, 2) and cap.ingest(synth, 5, b)
    assert cap.take == a and cap.confirm(cap.ready()) and cap.take == b
    assert not cap.confirm(stale)
    print("E4-LOCAL offline: exact stereo, isolation, bounded capture, A/B confirmation passed.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true", required=True)
    parser.parse_args()
    if not __debug__:
        parser.error("Run without Python optimization")
    self_test()
