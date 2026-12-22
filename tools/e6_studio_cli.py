#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Offline desktop STUDIO proof. Reads PCM16 WAV files; never opens a device."""
import argparse
from hashlib import sha256
import os
from pathlib import Path
import subprocess
import sys
from tempfile import NamedTemporaryFile, TemporaryDirectory
import wave

from e6_studio_host import FRAME_BYTES, MAX_RENDER_FRAMES, read_media, require, wav_bytes
from e6_studio_session_host import BLOCK_FRAMES, Session


def publish(output, pcm):
    """Publish complete bytes to a new name; no fallback to overwrite."""
    require(output.suffix.lower() == ".wav", "output must be a new WAV")
    wav = wav_bytes(pcm)
    path = None
    try:
        with NamedTemporaryFile(dir=output.parent, prefix=".studio-", delete=False) as temp:
            path = Path(temp.name)
            require(temp.write(wav) == len(wav), "short write")
            temp.flush()
            os.fsync(temp.fileno())
        # Atomic name publication: hard link fails if output already exists.
        os.link(path, output)
    finally:
        if path is not None:
            path.unlink(missing_ok=True)
    return sha256(wav).hexdigest()


def run(args):
    require(args.source.is_file(), "source must be a regular WAV")
    if args.mode == "record":
        # No monitor input is read: this route copies only explicitly named capture.
        pcm = read_media(args.source, args.sha256)
        frames = len(pcm) // FRAME_BYTES
        require(frames <= MAX_RENDER_FRAMES, "capture exceeds offline proof limit")
        chunks = (pcm[i:i + FRAME_BYTES * BLOCK_FRAMES]
                  for i in range(0, len(pcm), FRAME_BYTES * BLOCK_FRAMES))
        return publish(args.output, b"".join(chunks))
    require(0 < args.frames <= MAX_RENDER_FRAMES, "invalid render duration")
    session = Session()
    identity = session.add_media(args.source, args.sha256)
    session.select(identity, args.cue, args.start, args.end)
    rendered = bytearray()
    for i in range(0, args.frames, BLOCK_FRAMES):
        rendered.extend(session.block(min(BLOCK_FRAMES, args.frames - i)))
    return publish(args.output, rendered)


def self_test():
    with TemporaryDirectory() as temp:
        root = Path(temp)
        source = root / "original.wav"
        data = wav_bytes(b"\x01\x00\xfe\xff\x02\x00\xfc\xff")
        source.write_bytes(data)
        digest = sha256(data).hexdigest()
        out = root / "out.wav"

        def cli(mode, output, *tail, fingerprint=digest):
            return subprocess.run([sys.executable, "-B", str(Path(__file__).resolve()),
                                   mode, "--source", str(source), "--sha256", fingerprint,
                                   "--output", str(output), *tail], capture_output=True, text=True)

        r = cli("render", out, "--cue", "1", "--start", "0", "--end", "2", "--frames", "3")
        expected = wav_bytes(b"\x02\x00\xfc\xff\x01\x00\xfe\xff\x02\x00\xfc\xff")
        require(r.returncode == 0 and out.read_bytes() == expected
                and r.stdout.strip() == sha256(expected).hexdigest(), "render failed")
        require(cli("record", out).returncode != 0 and out.read_bytes() == expected,
                "existing output was not preserved")
        require(cli("record", source).returncode != 0 and source.read_bytes() == data,
                "original source was not preserved")
        rejected = root / "rejected.wav"
        require(cli("record", rejected, fingerprint="0" * 64).returncode != 0
                and not rejected.exists(), "wrong identity wrote output")
        capture = root / "capture.wav"
        require(cli("record", capture).returncode == 0 and capture.read_bytes() == data,
                "explicit capture output did not match")
        require(not list(root.glob(".studio-*")), "temporary file leaked")
    print("PASS: offline subprocess render/loop, explicit capture, identity and atomic no-overwrite")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    commands = parser.add_subparsers(dest="mode")
    for name, help_text in (("render", "render monitor cue/loop"),
                            ("record", "save an explicit disposable WAV capture, without monitor")):
        cmd = commands.add_parser(name, help=help_text)
        cmd.add_argument("--source", type=Path, required=True, help="stereo PCM16 44.1 kHz WAV")
        cmd.add_argument("--sha256", required=True, help="expected SHA-256 of the source WAV")
        cmd.add_argument("--output", type=Path, required=True, help="new local WAV path")
        if name == "render":
            for arg in ("cue", "start", "end", "frames"):
                cmd.add_argument("--" + arg, type=int, required=True)
    args = parser.parse_args()
    if args.self_test and args.mode is None:
        self_test()
    elif args.mode and not args.self_test:
        try:
            print(run(args))
        except (OSError, ValueError, EOFError, wave.Error) as exc:
            parser.exit(1, f"STUDIO offline: {exc}\n")
    else:
        parser.error("choose render, record, or --self-test")


if __name__ == "__main__":
    main()
