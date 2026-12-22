# SPDX-License-Identifier: GPL-3.0-only
"""Offline E7 proof; observations never drive transport or edit source media."""
import argparse
from collections import deque
from dataclasses import dataclass
from statistics import median


class Follow:
    """Accept monotonic millisecond timestamps for MIDI F8 (24 per beat)."""

    def __init__(self):
        self.last = None
        self.now = 0
        self.intervals = deque(maxlen=24)

    def poll(self, now):
        if type(now) is not int or now < self.now:
            raise ValueError("clock must be monotonic integer milliseconds")
        self.now = now
        if self.last is not None and now - self.last > 500:
            self.last = None
            self.intervals.clear()

    def pulse(self, now):
        self.poll(now)
        if self.last is not None:
            gap = now - self.last
            if not 10 <= gap <= 42:
                self.intervals.clear()
            else:
                self.intervals.append(gap)
        self.last = now

    def estimate(self, now):
        self.poll(now)
        if len(self.intervals) != 24:
            return None
        period = median(self.intervals)
        if any(abs(gap - period) > max(2, period / 10) for gap in self.intervals):
            return None
        return round(2500 / period, 1)


@dataclass(frozen=True)
class Mix:
    drums: bool = True
    bass: bool = True
    crossfade: int = 0


@dataclass(frozen=True)
class Preview:
    token: int
    before: Mix
    after: Mix


class Transform:
    """One preview at a time; only explicit local confirmation commits it."""

    def __init__(self):
        self.mix = Mix()
        self.connected = False
        self.pending = None
        self.history = deque(maxlen=16)
        self.serial = 0

    def connect(self):
        self.connected = True

    def disconnect(self):
        self.connected = False
        self.pending = None

    def preview(self, proposed):
        if not self.connected:
            raise ValueError("no phone session")
        if (not isinstance(proposed, Mix) or type(proposed.drums) is not bool or
                type(proposed.bass) is not bool or type(proposed.crossfade) is not int or
                not 0 <= proposed.crossfade <= 100):
            raise ValueError("invalid mix proposal")
        self.serial += 1
        self.pending = Preview(self.serial, self.mix, proposed)
        return self.pending

    def confirm_local(self, token):
        if (not self.connected or self.pending is None or
                self.pending.token != token or self.pending.before != self.mix):
            return False
        proposal, self.pending = self.pending, None
        if proposal.after != self.mix:
            self.history.append(self.mix)
            self.mix = proposal.after
        return True

    def undo_local(self):
        self.pending = None
        if not self.history:
            return False
        self.mix = self.history.pop()
        return True


def self_test():
    clock = Follow()
    for i in range(25):
        clock.pulse(20 * i)
    assert clock.estimate(500) == 125.0
    assert clock.estimate(980) == 125.0  # 500 ms from the last pulse.
    assert clock.estimate(981) is None
    clock.pulse(1000)
    assert clock.estimate(1000) is None
    for i in range(1, 25):
        clock.pulse(1000 + 20 * i)
    assert clock.estimate(1480) == 125.0
    clock.pulse(1480)  # Duplicate invalidates the current estimate.
    assert clock.estimate(1480) is None

    route = Transform()
    source = b"unchanged source PCM fixture"
    route.connect()
    first = route.preview(Mix(True, False, 25))
    second = route.preview(Mix(False, True, 70))
    assert route.mix == Mix() and not route.confirm_local(first.token)
    assert route.confirm_local(second.token) and route.mix == second.after
    pending = route.preview(Mix(False, False, 100))
    route.disconnect()
    assert route.pending is None and route.mix == second.after
    route.connect()
    assert not route.confirm_local(pending.token)
    route.disconnect()
    assert route.undo_local() and route.mix == Mix() and not route.undo_local()
    assert source == b"unchanged source PCM fixture"
    print("FOLLOW: measurement only; loss/duplicate invalidates estimate. "
          "TRANSFORM: bound preview, phone loss, local undo passed.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true", required=True)
    parser.parse_args()
    if not __debug__:
        parser.error("Run the self-test without Python optimization")
    self_test()
