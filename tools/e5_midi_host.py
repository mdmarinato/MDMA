#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Offline E5-MIDI proof. No MIDI device, network, firmware or Mixxx dependency."""
import argparse
from dataclasses import dataclass
from pathlib import Path
import struct
import wave


@dataclass(frozen=True)
class Event:
    source: str
    session: int
    sequence: int
    midi: bytes


class Mapper:
    """Envelope fields are fixture metadata, not part of MIDI CC."""
    def __init__(self):
        self.session = 0
        self.armed = False
        self.last = 0
        self.gain_b = 8                 # sixteenths, linear and bounded

    def start(self):
        self.session += 1
        self.last = 0
        self.armed = True
        return self.session

    def stop(self):
        self.armed = False

    def handle(self, event):
        if (not self.armed or event.source != "encoder-fixture"
                or event.session != self.session or event.sequence <= self.last):
            return False
        # Private fixture assignment: MIDI channel 16, CC 20, +1 / -1.
        midi = event.midi
        if len(midi) != 3 or midi[:2] != b"\xbf\x14" or midi[2] not in (1, 127):
            return False
        self.last = event.sequence
        old = self.gain_b
        self.gain_b = min(16, max(0, old + (1 if midi[2] == 1 else -1)))
        return self.gain_b != old


def write_wav(path, frames, gain=16):
    with wave.open(str(path), "wb") as wav:
        wav.setparams((2, 2, 44100, 0, "NONE", "not compressed"))
        wav.writeframes(b"".join(struct.pack("<hh", left * gain // 16, right * gain // 16)
                                 for left, right in frames))


def read_wav(path):
    with wave.open(str(path), "rb") as wav:
        require((wav.getnchannels(), wav.getsampwidth(), wav.getframerate()) == (2, 2, 44100),
                "expected 44.1 kHz stereo PCM16")
        return list(struct.iter_unpack("<hh", wav.readframes(wav.getnframes())))


def require(condition, message):
    if not condition:
        raise AssertionError(message)


def run(folder):
    folder.mkdir(parents=True, exist_ok=True)
    original = [(12000 if i % 441 == 0 else 0,
                 -8000 if i % 441 == 220 else 0) for i in range(4410)]
    source_path, deck_a_path, local_path = (folder / f"{n}.wav" for n in ("source", "deck-a", "local"))
    for path in (source_path, deck_a_path, local_path):
        write_wav(path, original)
    unchanged = {path: path.read_bytes() for path in (source_path, deck_a_path, local_path)}
    source = read_wav(source_path)
    require(source == original, "synthetic stereo fixture changed")

    mapper = Mapper()
    up, down = b"\xbf\x14\x01", b"\xbf\x14\x7f"
    def event(seq, midi=up, source="encoder-fixture", session=None):
        return Event(source, mapper.session if session is None else session, seq, midi)

    def snap(name, gain):
        require(mapper.gain_b == gain, f"{name}: expected gain {gain}/16")
        out = folder / f"deck-b-{name}.wav"
        write_wav(out, source, mapper.gain_b)
        actual = read_wav(out)
        expected = [(l * gain // 16, r * gain // 16) for l, r in original]
        require(actual == expected, f"{name}: PCM changed unexpectedly")
        print(f"{name}: gain={gain}/16, peaks L={max(l for l, _ in actual)} "
              f"R={min(r for _, r in actual)}")

    require(not mapper.handle(event(1)), "disarmed event applied")
    first = mapper.start()
    snap("baseline", 8)
    require(mapper.handle(event(1)), "positive detent ignored")
    snap("up", 9)
    for ignored in (event(1), event(2, source="deck-b-feedback"),
                    event(2, b"\xbe\x14\x01"), event(2, b"\xbf\x15\x01"),
                    event(2, b"\xbf\x14"), event(2, b"\xbf\x14\x00"),
                    event(2, b"\xbf\x14\x02"), event(2, b"\xbf\x14\xff")):
        require(not mapper.handle(ignored), "duplicate, feedback or invalid CC applied")
    snap("ignored", 9)
    require(mapper.handle(event(2, down)), "negative detent ignored")
    snap("down", 8)
    for seq in range(3, 11):
        require(mapper.handle(event(seq)), "upper bound not reached")
    require(not mapper.handle(event(11)), "gain exceeded unity")
    snap("max", 16)
    for seq in range(12, 28):
        require(mapper.handle(event(seq, down)), "lower bound not reached")
    require(not mapper.handle(event(28, down)), "gain exceeded zero")
    snap("mute", 0)
    mapper.stop()
    require(not mapper.handle(event(29)), "disconnected event applied")
    mapper.start()
    require(not mapper.handle(event(29, session=first)), "stale session event applied")
    require(mapper.handle(event(1)), "fresh session event ignored")
    snap("rearmed", 1)
    require(all(p.read_bytes() == content for p, content in unchanged.items()),
            "deck A/local/source WAV changed")
    print("PASS: fixture only; no MIDI output/echo, device, Mixxx or physical T03 exercised.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True, help="new disposable output directory")
    args = parser.parse_args()
    if args.out.exists():
        parser.error("--out already exists; choose a new disposable directory")
    run(args.out)
