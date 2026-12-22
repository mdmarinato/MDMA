#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Offline one-file cue/loop archetype. Reads a project; never records or edits it."""
import argparse
from hashlib import sha256
from io import BytesIO
import json
from pathlib import Path
import re
import struct
from tempfile import TemporaryDirectory
import wave


RATE = 44100
FRAME_BYTES = 4
MAX_WAV_BYTES = 16 * 1024 * 1024
MAX_RENDER_FRAMES = 10 * RATE
MAX_PROJECT_BYTES = 4096
FIELDS = {"version", "media", "sha256", "cue", "loop"}


def require(condition, why):
    if not condition:
        raise ValueError(why)


def bounded_read(path, limit):
    with path.open("rb") as stream:
        raw = stream.read(limit + 1)
    require(len(raw) <= limit, f"{path.name}: file exceeds proof limit")
    return raw


def read_project(path):
    def strict_object(pairs):
        obj = dict(pairs)
        require(len(obj) == len(pairs), "duplicate project field")
        return obj

    p = json.loads(bounded_read(path, MAX_PROJECT_BYTES), object_pairs_hook=strict_object)
    require(type(p) is dict and set(p) == FIELDS, "invalid project fields")
    require(type(p["version"]) is int and p["version"] == 1, "unsupported project version")
    name = p["media"]
    require(type(name) is str and re.fullmatch(r"[\w-][\w .-]*\.wav", name, re.ASCII),
            "media must be a single sibling .wav filename")
    require(type(p["sha256"]) is str and re.fullmatch(r"[a-f0-9]{64}", p["sha256"]),
            "invalid media identity")
    loop = p["loop"]
    require(type(p["cue"]) is int and type(loop) is list and len(loop) == 2
            and all(type(i) is int for i in loop), "cue and loop must be frame integers")
    require(0 <= loop[0] <= p["cue"] < loop[1], "cue must fall inside [loop start, end)")
    return p


def read_media(path, digest):
    require(not path.is_symlink(), "media selection cannot be a symlink")
    raw = bounded_read(path, MAX_WAV_BYTES)
    require(sha256(raw).hexdigest() == digest, "wrong media identity; render muted")
    require(len(raw) >= 12 and raw[:4] == b"RIFF" and raw[8:12] == b"WAVE"
            and struct.unpack_from("<I", raw, 4)[0] == len(raw) - 8,
            "invalid or truncated WAV container; render muted")
    with wave.open(BytesIO(raw), "rb") as wav:
        require((wav.getnchannels(), wav.getsampwidth(), wav.getframerate(), wav.getcomptype())
                == (2, 2, RATE, "NONE"), "proof requires stereo PCM16 44.1 kHz")
        count = wav.getnframes()
        pcm = wav.readframes(count)
        require(count > 0 and len(pcm) == count * FRAME_BYTES,
                "truncated WAV PCM; render muted")
    return pcm


def wav_bytes(pcm):
    out = BytesIO()
    with wave.open(out, "wb") as wav:
        wav.setparams((2, 2, RATE, 0, "NONE", "not compressed"))
        wav.writeframes(pcm)
    return out.getvalue()


def render(project, frames):
    require(type(frames) is int and 0 < frames <= MAX_RENDER_FRAMES,
            f"render length must be 1–{MAX_RENDER_FRAMES} frames")
    p = read_project(project)
    pcm = read_media(project.parent / p["media"], p["sha256"])
    start, end = p["loop"]
    cue = p["cue"]
    require(end <= len(pcm) // FRAME_BYTES, "loop exceeds media")
    first = min(frames, end - cue)
    count, rest = divmod(frames - first, end - start)
    head = pcm[cue * FRAME_BYTES:(cue + first) * FRAME_BYTES]
    lap = pcm[start * FRAME_BYTES:end * FRAME_BYTES] if count else b""
    tail = pcm[start * FRAME_BYTES:(start + rest) * FRAME_BYTES]
    return wav_bytes(head + lap * count + tail)


def write_render(project, frames, out):
    require(out.suffix.lower() == ".wav", "render output must be a new .wav file")
    data = render(project, frames)
    with out.open("xb") as stream:
        stream.write(data)
    return sha256(data).hexdigest()


def self_test():
    with TemporaryDirectory() as root:
        root = Path(root)
        project = root / "set.json"
        media = root / "selection.wav"
        original = b"".join(struct.pack("<hh", x, -2 * x) for x in (1, 2, 3, 4, 5))
        good = wav_bytes(original)
        p = dict(version=1, media=media.name, sha256=sha256(good).hexdigest(),
                 cue=2, loop=[1, 4])
        project.write_text(json.dumps(p), encoding="utf-8")
        project_bytes = project.read_bytes()
        media.write_bytes(good)
        a, b = root / "a.wav", root / "b.wav"
        digest = write_render(project, 9, a)
        require(write_render(project, 9, b) == digest and b.read_bytes() == a.read_bytes(),
                "reopen differs")
        expected = b"".join(struct.pack("<hh", x, -2 * x) for x in (3, 4, 2, 3, 4, 2, 3, 4, 2))
        require(a.read_bytes() == wav_bytes(expected), "cue or loop lost PCM integrity")

        def reject(path, n=9):
            try:
                write_render(path, n, root / "blocked.wav")
            except (OSError, ValueError, EOFError, wave.Error):
                require(not (root / "blocked.wav").exists(), "invalid render wrote output")
            else:
                raise ValueError("invalid render unexpectedly accepted")

        reject(project, MAX_RENDER_FRAMES + 1)
        media.unlink()
        reject(project)
        media.write_bytes(wav_bytes(bytes(len(original))))
        reject(project)
        truncated = good[:-4]
        media.write_bytes(truncated)
        reject(project)                        # stored identity mismatch
        altered = root / "altered.json"
        adjusted_riff = truncated[:4] + struct.pack("<I", len(truncated) - 8) + truncated[8:]
        for cut in (truncated, adjusted_riff):
            media.write_bytes(cut)
            altered.write_text(json.dumps({**p, "sha256": sha256(cut).hexdigest()}))
            reject(altered)                    # RIFF truncation, then PCM short read
        media.write_bytes(good)
        altered.write_text(json.dumps({**p, "loop": [1, 6]}))
        reject(altered)
        require(project.read_bytes() == project_bytes and media.read_bytes() == good,
                "source files changed")
        try:
            write_render(project, 9, a)
        except FileExistsError:
            require(a.read_bytes() == wav_bytes(expected), "existing output changed")
        else:
            raise ValueError("existing render was not protected")
        print(f"PASS: deterministic stereo cue/loop; reopen SHA-256 {digest}")
        print("PASS: missing, wrong, truncated, out-of-range or oversized inputs write no output")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--project", type=Path)
    parser.add_argument("--frames", type=int)
    parser.add_argument("--out", type=Path)
    args = parser.parse_args()
    if args.self_test and all(x is None for x in (args.project, args.frames, args.out)):
        self_test()
    elif not args.self_test and all(x is not None for x in (args.project, args.frames, args.out)):
        try:
            print(write_render(args.project, args.frames, args.out))
        except (OSError, ValueError, EOFError, wave.Error) as error:
            parser.exit(1, f"Render refused: {error}\n")
    else:
        parser.error("use --self-test or all of --project, --frames and --out")


if __name__ == "__main__":
    main()
