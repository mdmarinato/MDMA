#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Offline FM-1 update from a verified MDMA 1.2.9 file. No device access."""
import hashlib
import pathlib
import sys

BASE = "fe5bd26058ab56d20993802d49152d4d7a090124a910f16f6cda59e982649b0d"
TARGET = "a404cb7c10bce4fee64705c964ec359c70f1f539e923322436f546022974c141"
SIZE = 612252
EDITS = {0: 46, 1: 128, 2: 98, 3: 38, 69: 140, 70: 96,
         17428: 185, 17429: 181, 17430: 136, 17431: 144,
         17460: 130, 17461: 87, 17462: 191, 17463: 86,
         447857: 7, 447859: 162, 497629: 163, 497631: 19}


def update(data):
    if len(data) != SIZE or hashlib.sha256(data).hexdigest() != BASE:
        raise ValueError("Select the unchanged MDMA 1.2.9 FM-1 package.")
    output = bytearray(data)
    for position, value in EDITS.items():
        output[position] = value
    if hashlib.sha256(output).hexdigest() != TARGET:
        raise ValueError("Output digest mismatch. Do not install.")
    return output


def main():
    if len(sys.argv) != 2:
        raise SystemExit("Usage: python3 mdma-1.3.0.py mdma-1.2.9.fwsc")
    base = pathlib.Path(sys.argv[1])
    output = base.with_name("mdma-1.3.0.fwsc")
    try:
        if base.stat().st_size != SIZE:
            raise ValueError("Wrong file size.")
        data = update(base.read_bytes())
        with output.open("xb") as stream:
            stream.write(data)
        if hashlib.sha256(output.read_bytes()).hexdigest() != TARGET:
            raise ValueError("Disk verification failed. Do not install.")
    except (OSError, ValueError) as exc:
        raise SystemExit(str(exc)) from exc
    print(TARGET, output)


if __name__ == "__main__":
    main()
