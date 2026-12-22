#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Offline E6 session: a bounded media library and separate monitor/record paths."""
import argparse
from dataclasses import dataclass
from hashlib import sha256
import os
from pathlib import Path
import struct
from tempfile import NamedTemporaryFile, TemporaryDirectory
from unittest.mock import patch
import wave

from e6_studio_host import (FRAME_BYTES, MAX_RENDER_FRAMES,
                            read_media, require, wav_bytes)

BLOCK_FRAMES = 256
MAX_LIBRARY_BYTES = 16 * 1024 * 1024


@dataclass(frozen=True)
class Media:
    pcm: bytes

    @property
    def frames(self):
        return len(self.pcm) // FRAME_BYTES


class Session:
    def __init__(self):
        self.library = {}
        self._library_bytes = 0
        self._media = None
        self._start = self._stop = self._cue = self._cursor = 0
        self._recording = None

    def add_media(self, path, digest):
        require(isinstance(digest, str) and len(digest) == 64, "expected media SHA-256")
        pcm = read_media(path, digest)
        if digest not in self.library:
            require(self._library_bytes + len(pcm) <= MAX_LIBRARY_BYTES, "library full")
            self.library[digest] = Media(pcm)
            self._library_bytes += len(pcm)
        return digest

    def select(self, digest, cue, start, stop):
        media = self.library.get(digest)
        require(media is not None, "media identity not in library")
        require(all(type(x) is int for x in (cue, start, stop))
                and 0 <= start <= cue < stop <= media.frames, "invalid cue/loop")
        self._media, self._start, self._stop = media, start, stop
        self._cue = self._cursor = cue

    def rec_cue(self):
        require(self._media is not None, "no selected media")
        self._cursor = self._cue

    def arm_recording(self):
        require(self._recording is None, "recording already armed")
        self._recording = bytearray()

    def cancel_recording(self):
        self._recording = None

    def block(self, frames, capture=None):
        require(type(frames) is int and 1 <= frames <= BLOCK_FRAMES, "invalid block length")
        if capture is not None:
            require(type(capture) is bytes and len(capture) == frames * FRAME_BYTES,
                    "capture must be a complete PCM16 stereo block")
        if self._recording is not None:
            require(capture is not None, "recording requires explicit capture input")
            require(len(self._recording) + len(capture) <= MAX_RENDER_FRAMES * FRAME_BYTES,
                    "recording exceeds host proof limit")
            self._recording.extend(capture)
        if self._media is None:
            return bytes(frames * FRAME_BYTES)
        output = bytearray()
        while frames:
            n = min(frames, self._stop - self._cursor)
            output.extend(self._media.pcm[self._cursor * FRAME_BYTES:
                                          (self._cursor + n) * FRAME_BYTES])
            self._cursor += n
            if self._cursor == self._stop:
                self._cursor = self._start
            frames -= n
        return bytes(output)

    def finish_recording(self, destination):
        require(self._recording, "no captured frames")
        require(destination.suffix.lower() == ".wav", "destination must be a new WAV")
        data = wav_bytes(self._recording)
        digest = sha256(data).hexdigest()
        # Stage on the same filesystem. A hard link publishes exclusively
        # without ever exposing a half-written destination or replacing it.
        with NamedTemporaryFile(dir=destination.parent, prefix=".mdma-take-",
                                suffix=".tmp", delete=False) as handle:
            stage = Path(handle.name)
        try:
            with stage.open("wb") as handle:
                require(handle.write(data) == len(data), "short recording write")
                handle.flush()
                os.fsync(handle.fileno())
            require(read_media(stage, digest) == self._recording, "recording verify failed")
            os.link(stage, destination)
        finally:
            stage.unlink()
        self._recording = None
        return digest


def self_test():
    def pcm(*values):
        return b"".join(struct.pack("<hh", x, -2 * x) for x in values)

    def rejected(operation, error=(OSError, ValueError, EOFError, wave.Error)):
        try:
            operation()
        except error:
            return
        raise AssertionError("invalid operation accepted")

    with TemporaryDirectory() as temp:
        root = Path(temp)
        source = root / "source.wav"
        other = root / "library.wav"
        original = wav_bytes(pcm(1, 2, 3, 4, 5))
        other_bytes = wav_bytes(pcm(40, 50))
        source.write_bytes(original)
        other.write_bytes(other_bytes)
        sha = sha256(original).hexdigest()
        other_sha = sha256(other_bytes).hexdigest()
        session = Session()
        require(session.block(1) == pcm(0), "unselected monitor not silent")
        require(session.add_media(source, sha) == sha, "wrong identity")
        session.add_media(other, other_sha)
        rejected(lambda: session.add_media(other, sha))
        session.select(other_sha, 0, 0, 2)
        require(session.block(3) == pcm(40, 50, 40), "library selection not isolated")
        session.select(sha, 2, 1, 4)
        rejected(lambda: session.select(sha, 2, 0, 6))
        session.arm_recording()
        rejected(lambda: session.block(2))
        rejected(lambda: session.block(2, pcm(90)))
        require(session.block(2, pcm(91, 92)) == pcm(3, 4), "capture leaked to monitor")
        require(session.block(3, pcm(93, 94, 95)) == pcm(2, 3, 4), "loop not preserved")
        rejected(lambda: session.finish_recording(source), FileExistsError)
        destination = root / "record.wav"
        with patch("os.link", side_effect=OSError("simulated publication failure")):
            rejected(lambda: session.finish_recording(destination))
        require(not destination.exists() and not list(root.glob(".mdma-take-*")),
                "failed publication left a visible take")
        digest = session.finish_recording(destination)
        recorded = wav_bytes(pcm(91, 92, 93, 94, 95))
        require(destination.read_bytes() == recorded and digest == sha256(recorded).hexdigest(),
                "monitor leaked to recording")
        session.rec_cue()
        require(session.block(5) == pcm(3, 4, 2, 3, 4), "cue restart not deterministic")
        session.arm_recording()
        session.block(1, pcm(98))
        session.cancel_recording()
        rejected(lambda: session.finish_recording(root / "cancelled.wav"))
        require(not (root / "cancelled.wav").exists(), "cancel wrote output")
        require(source.read_bytes() == original and other.read_bytes() == other_bytes,
                "original media changed")
        print("PASS: library identity, block cue/loop, isolated PCM16 capture, exclusive output and cancel")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true", required=True)
    parser.parse_args()
    self_test()
