#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Offline FOLLOW/TRANSFORM fixture using manually indexed PCM beats."""
import argparse
from hashlib import sha256
from io import BytesIO
from pathlib import Path
import re
import struct
from tempfile import TemporaryDirectory
import wave

RATE = 44100
FRAME_BYTES = 4
MAX_FRAMES = 10 * RATE
MAX_BYTES = MAX_FRAMES * FRAME_BYTES + 4096


def check(condition, why):
    if not condition:
        raise ValueError(why)


def wav_bytes(pcm):
    out = BytesIO()
    with wave.open(out, "wb") as stream:
        stream.setparams((2, 2, RATE, 0, "NONE", "not compressed"))
        stream.writeframes(pcm)
    return out.getvalue()


def plan(path, digest, frames_per_beat, beat):
    check(type(digest) is str and re.fullmatch("[a-f0-9]{64}", digest),
          "expected source SHA-256")
    check(type(frames_per_beat) is int and 0 < frames_per_beat <= MAX_FRAMES
          and type(beat) is int and 0 <= beat < MAX_FRAMES,
          "choose a manual grid and a zero-based beat")
    with path.open("rb") as stream:
        raw = stream.read(MAX_BYTES + 1)
    check(len(raw) <= MAX_BYTES and sha256(raw).hexdigest() == digest,
          "source exceeds limit or does not match the pinned identity")
    check(len(raw) >= 12 and raw[:4] == b"RIFF" and raw[8:12] == b"WAVE"
          and struct.unpack_from("<I", raw, 4)[0] + 8 == len(raw),
          "invalid/truncated WAV container")
    with wave.open(BytesIO(raw), "rb") as stream:
        check((stream.getnchannels(), stream.getsampwidth(), stream.getframerate(),
               stream.getcomptype()) == (2, 2, RATE, "NONE"),
              "expected stereo PCM16 44.1 kHz")
        frames = stream.getnframes()
        check(0 < frames <= MAX_FRAMES, "invalid duration")
        pcm = stream.readframes(frames)
        check(len(pcm) == frames * FRAME_BYTES, "truncated PCM")
    start, end = beat * frames_per_beat, (beat + 1) * frames_per_beat
    check(end <= frames, "selected beat must fit in source")
    a, b = start * FRAME_BYTES, end * FRAME_BYTES
    rendered = wav_bytes(pcm[:a] + bytes(b - a) + pcm[b:])
    token = sha256(f"e7-mute-stereo-v1:{digest}:{frames_per_beat}:{beat}".encode("ascii")).hexdigest()
    return token, start, end, rendered


def apply(path, digest, frames_per_beat, beat, confirmation, out):
    token, start, end, rendered = plan(path, digest, frames_per_beat, beat)
    check(confirmation == token, "confirmation does not match the selected preview")
    check(out.suffix.lower() == ".wav", "write only to a new WAV")
    with out.open("xb") as stream:
        stream.write(rendered)
    return token, start, end, sha256(rendered).hexdigest()


def self_test():
    with TemporaryDirectory() as root:
        root = Path(root)
        source, out = root / "source.wav", root / "applied.wav"
        raw = b"".join(struct.pack("<hh", x, -2 * x) for x in range(1, 25))
        original = wav_bytes(raw)
        source.write_bytes(original)
        digest = sha256(original).hexdigest()
        token, start, end, rendered = plan(source, digest, 6, 1)
        expected = wav_bytes(raw[:24] + bytes(24) + raw[48:])
        check((start, end) == (6, 12) and rendered == expected
              and sorted(x.name for x in root.iterdir()) == ["source.wav"],
              "preview wrote output or rendered incorrect stereo PCM")

        def refuse(path, sha, beat, confirm):
            try:
                apply(path, sha, 6, beat, confirm, out)
            except (OSError, ValueError, EOFError, wave.Error):
                check(not out.exists(), "refused apply wrote output")
            else:
                raise AssertionError("unsafe apply accepted")

        refuse(source, digest, 1, "")
        refuse(source, digest, 2, token)
        refuse(source, digest, 4, token)
        corrupt = root / "corrupt.wav"
        corrupt.write_bytes(original[:-4])
        refuse(corrupt, digest, 1, token)
        damaged = corrupt.read_bytes()
        damaged = damaged[:4] + struct.pack("<I", len(damaged) - 8) + damaged[8:]
        corrupt.write_bytes(damaged)
        refuse(corrupt, sha256(damaged).hexdigest(), 1, token)
        wrong = root / "wrong.wav"
        wrong.write_bytes(wav_bytes(bytes(len(raw))))
        refuse(wrong, digest, 1, token)
        _, _, _, output_hash = apply(source, digest, 6, 1, token, out)
        check(out.read_bytes() == expected and source.read_bytes() == original,
              "unexpected applied PCM or source modified")
        out.unlink()                   # undo uses the unmodified source, never an inverse DSP
        check(plan(source, digest, 6, 1)[3] == expected and source.read_bytes() == original,
              "discard/re-preview failed")
        print(f"PASS: manual beat [6,12), stereo PCM, preview/apply/undo {output_hash}")
        print("PASS: invalid selection, absent confirmation, wrong or truncated audio refused")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="mode", required=True)
    sub.add_parser("self-test")
    for name in ("preview", "apply"):
        cmd = sub.add_parser(name)
        cmd.add_argument("source", type=Path)
        cmd.add_argument("--sha256", required=True)
        cmd.add_argument("--frames-per-beat", required=True, type=int)
        cmd.add_argument("--beat", required=True, type=int)
        if name == "apply":
            cmd.add_argument("--confirm", required=True)
            cmd.add_argument("--out", required=True, type=Path)
    args = parser.parse_args()
    try:
        if args.mode == "self-test":
            self_test()
        elif args.mode == "preview":
            token, start, end, rendered = plan(args.source, args.sha256, args.frames_per_beat, args.beat)
            print(f"preview only: mute stereo frames [{start},{end})")
            print(f"output_sha256={sha256(rendered).hexdigest()}")
            print(f"confirm={token}")
        else:
            _, start, end, digest = apply(args.source, args.sha256, args.frames_per_beat,
                                          args.beat, args.confirm, args.out)
            print(f"muted stereo frames [{start},{end}); output_sha256={digest}")
    except (OSError, ValueError, EOFError, wave.Error) as error:
        parser.exit(1, f"Refused: {error}\n")


if __name__ == "__main__":
    main()
