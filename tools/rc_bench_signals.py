#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Make low-amplitude labeled stereo fixtures for a manual bench, not a playback tool."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import struct
import wave


def write_signal(path, rate, freq, left, right):
    frames = rate * 2  # silence, then a smooth attack; count before comparing rates
    silence, rise = rate // 4, rate // 100
    data = bytearray(frames * 4)
    for k in range(silence, frames):
        env = min(1., (k-silence) / rise, (frames-1-k) / rise)
        value = math.sin(2 * math.pi * freq * (k-silence) / rate) * env
        struct.pack_into("<hh", data, k * 4, round(value * left), round(value * right))
    with path.open("xb") as f:
        with wave.open(f, "wb") as w:
            w.setparams((2, 2, rate, frames, "NONE", "not compressed"))
            w.writeframes(data)
    with wave.open(str(path), "rb") as r:
        assert r.getparams()[:4] == (2, 2, rate, frames) and r.readframes(frames) == data
    return {"file": path.name, "sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
            "rate": rate, "frames": frames, "freqHz": freq,
            "silentFrames": silence, "riseFrames": rise, "peakMaxPCM": max(abs(left), abs(right)),
            "leftScalePCM": left, "rightScalePCM": right}


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("new_directory", type=Path, help="create this directory; never overwrites")
    args = p.parse_args()
    args.new_directory.mkdir()
    rows = []
    for rate in (44100, 48000):
        for name, freq, left, right in (("A", 440, 2600, -1300), ("B", 997, -1400, 2900)):
            target = args.new_directory / f"{name}-{rate}.wav"
            rows.append(write_signal(target, rate, freq, left, right))
    with (args.new_directory / "manifest.json").open("x") as f:
        json.dump(rows, f, indent=2)
        f.write("\n")


if __name__ == "__main__":
    main()
