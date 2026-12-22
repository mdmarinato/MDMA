#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Deterministic mixer tests; optional isolated FFmpeg loopback decoding."""
import argparse
from array import array
from collections import deque
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import io
import shutil
import struct
from threading import Event, Thread
import time
from types import SimpleNamespace
import unittest
import wave

from radio_ab import (BLOCK_BYTES, CAPACITY, Decoder, FRAMES, Inbox, Mixer, PRIME, RATE,
                      SILENCE, Transport, command_words, decoder_command, radio_url)


def pcm(left, right):
    return struct.pack("<hh", left, right) * FRAMES


A, B, C = pcm(12000, -8000), pcm(-4000, 16000), pcm(2000, -2000)


def fake(*blocks, finished=False):
    return SimpleNamespace(queue=deque(blocks, maxlen=CAPACITY), finished=finished)


class RadioTests(unittest.TestCase):
    def emit(self, owners, cross=0.5, trims=(1., 1.), *, xrun=False, frames=FRAMES):
        self.assertEqual(self.m.render(owners, cross, trims, self.output, frames, xrun),
                         not bool(self.m.fault))
        return bytes(self.output)

    def setUp(self):
        self.m = Mixer()
        self.output = bytearray(BLOCK_BYTES)

    def test_two_independent_decks_and_rearm(self):
        a, b = fake(*[A]*PRIME), fake(*[B]*(PRIME+12))
        self.assertEqual(self.emit((a, b), trims=(0., 0.)), SILENCE)
        ramp = self.emit((a, b))
        self.assertEqual(ramp[-4:], struct.pack("<hh", 1000, 1000))
        for _ in range(PRIME-2):
            self.assertEqual(self.emit((a, b)), pcm(1000, 1000))
        # A starves; its ramp cannot affect B or the crossfader value.
        loss = self.emit((a, b))
        self.assertEqual(loss[-4:], struct.pack("<hh", -500, 2000))
        self.assertEqual(self.emit((a, b)), pcm(-500, 2000))
        a.queue.extend([A] * (PRIME-1))
        self.assertEqual(self.emit((a, b)), pcm(-500, 2000))
        # Replace A; late old callbacks cannot enter the replacement queue.
        new_a = fake(*[C]*PRIME)
        a.queue.extend([A]*PRIME)
        self.assertEqual(self.emit((new_a, b))[-4:], struct.pack("<hh", -250, 1750))
        self.assertEqual(self.emit((new_a, b)), pcm(-250, 1750))
        self.assertEqual(self.emit((new_a, b), cross=1.)[-4:], struct.pack("<hh", -1000, 4000))
        self.assertEqual(self.emit((new_a, b), cross=1.), pcm(-1000, 4000))

    def test_replacement_never_gets_previous_gain(self):
        old, new = fake(*[A]*7), fake(*[B]*7)
        self.emit((old, None), cross=0.)
        self.assertEqual(self.emit((old, None), cross=0.), pcm(3000, -2000))
        new_count = len(new.queue)
        fade = self.emit((new, None), cross=0., trims=(0., 1.))
        self.assertGreater(struct.unpack_from("<h", fade)[0], 0)
        self.assertEqual(fade[-4:], bytes(4))
        self.assertEqual(len(new.queue), new_count)
        self.assertEqual(self.emit((new, None), cross=0., trims=(0., 1.)), SILENCE)

    def test_stop_and_quit_bypass_full_queue(self):
        i = Inbox()
        one, two = object(), object()
        for _ in range(16):
            self.assertTrue(i.submit(["gain", "a", "1"]))
        self.assertFalse(i.submit(["gain", "b", "1"]))
        self.assertTrue(i.submit(["stop", "a"]))
        self.assertEqual(i.active((one, two), (0, 0)), (None, two))
        self.assertTrue(all(ticket < i.stop_at[0] for ticket, _ in i.commands))
        self.assertTrue(i.submit(["quit"]))
        self.assertEqual(i.active((one, two), (0, 0)), (None, None))

    def test_station_detaches_before_close_and_never_autostarts(self):
        a, b, c = "http://local.test/A", "http://local.test/B", "http://local.test/New?ID=MiXeD"
        release, closing = Event(), Event()
        old = fake(*[A]*9)
        other = fake(*[B]*12)
        replacement = fake(*[C]*9)
        other.close = replacement.close = lambda: None
        opened = []

        def close_old():
            closing.set()
            release.wait(2)
            old.queue.clear()

        old.close = close_old
        choices = dict(zip((a, b, c), (old, other, replacement)))

        def open_fake(url):
            opened.append(url)
            return choices[url]

        t = Transport((a, b), open_fake)

        def send(line):
            self.assertTrue(t.inbox.submit(command_words(line)))
            if t.inbox.commands:
                return t.command(*t.inbox.commands.popleft())
            t.service_stop()

        try:
            for line in ("start a", "start b", "cross .6", "gain a .8", "gain b .75"):
                send(line)
            self.emit(*t.active())
            self.assertEqual(self.emit(*t.active()), pcm(510, 1160))
            with self.assertRaises(argparse.ArgumentTypeError):
                send("station a file:///tmp/x")
            self.assertIs(t.active()[0][0], old)
            send(" StAtIoN A " + c)
            self.assertTrue(closing.wait(1))
            self.assertEqual(t.active(), ((None, other), .6, (0., .75)))
            self.assertEqual(opened, [a, b])
            fade = self.emit(*t.active())
            self.assertEqual(fade[-4:], struct.pack("<hh", -450, 1800))
            self.assertEqual(self.emit(*t.active()), pcm(-450, 1800))
            with self.assertRaisesRegex(ValueError, "decoder anterior"):
                send("start a")
            release.set()
            t.closing[0].join(1)

            self.assertTrue(t.inbox.submit(["start", "a"]))
            self.assertTrue(t.inbox.submit(["stop", "a"]))
            t.service_stop()
            t.command(*t.inbox.commands.popleft())
            self.assertEqual(opened, [a, b])  # STOP fences a queued older START
            send("start a")
            self.assertEqual(opened, [a, b, c])
            self.assertEqual(t.active(), ((replacement, other), .6, (0., .75)))
            self.assertEqual(self.emit(*t.active()), pcm(-450, 1800))
        finally:
            release.set()
            t.close()

    def test_stop_during_decoder_creation_masks_stale_generation(self):
        stopped = Event()
        decoder = fake(*[A]*PRIME)
        decoder.close = stopped.set

        def open_and_stop(url):
            t.inbox.submit(["stop", "a"])
            return decoder

        t = Transport(("http://x/A", "http://x/B"), open_and_stop)
        try:
            self.assertTrue(t.inbox.submit(["start", "a"]))
            self.assertIsNone(t.command(*t.inbox.commands.popleft()))
            self.assertEqual(t.active()[0], (None, None))
            self.assertTrue(stopped.wait(1))
        finally:
            t.close()

    def test_levels_ramp_and_latched_fault(self):
        full = pcm(32767, -32768)
        a, b = fake(*[full]*9), fake(*[full]*9)
        self.assertEqual(self.emit((a, b), cross=0.)[-4:], struct.pack("<hh", 8192, -8192))
        middle = array("h")
        middle.frombytes(self.emit((a, b), cross=1.))
        self.assertEqual(set(middle), {-8192, 8192})
        self.assertEqual(self.emit((a, b), xrun=True), SILENCE)
        self.assertEqual(self.emit((a, b)), SILENCE)
        self.assertEqual(self.m.fault, "XRUN")

    def test_bad_format_and_short_prime(self):
        self.assertEqual(self.emit((fake(A, finished=True), None)), SILENCE)
        self.assertEqual(self.m.decks[0].state, "fim")
        self.assertEqual(self.emit((None, None), frames=FRAMES-1), SILENCE)
        self.assertEqual(self.emit((None, None)), SILENCE)
        self.assertEqual(self.m.fault, "unexpected output format")

    def test_explicit_urls_and_process_arguments(self):
        for value in ("file:///tmp/audio", "ftp://x/x", "http://", "http://x:70000/x",
                      "http://user:pass@host/x", "https://x/x y", "http://x/\nfoo"):
            with self.assertRaises(argparse.ArgumentTypeError):
                radio_url(value)
        url = "https://example.test/live?key=value"
        cmd = decoder_command("ffmpeg", url)
        self.assertEqual(cmd[cmd.index("-i")+1], url)
        self.assertNotIn("file", cmd[cmd.index("-protocol_whitelist")+1].split(","))


def ffmpeg_loopback():
    ffmpeg = shutil.which("ffmpeg")
    if ffmpeg is None:
        raise RuntimeError("FFmpeg was requested for the decoder integration test.")
    def wav(block):
        output = io.BytesIO()
        with wave.open(output, "wb") as w:
            w.setparams((2, 2, RATE, 0, "NONE", "not compressed"))
            w.writeframes(block * 20)
        return output.getvalue()
    files = {"/a": wav(A), "/b": wav(B), "/New?ID=MiXeD": wav(C)}
    class Handler(BaseHTTPRequestHandler):
        def log_message(self, *args):
            pass
        def do_GET(self):
            if self.path not in files:
                self.send_error(404)
                return
            data = files[self.path]
            self.send_response(200)
            self.send_header("Content-Type", "audio/wav")
            self.send_header("Content-Length", str(len(data)))
            self.end_headers()
            self.wfile.write(data)

    server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
    thread = Thread(target=server.serve_forever, daemon=True)
    thread.start()
    root = f"http://127.0.0.1:{server.server_port}"
    t = Transport((root + "/a", root + "/b"), lambda url: Decoder(ffmpeg, url))

    def command(line):
        assert t.inbox.submit(command_words(line))
        if t.inbox.commands:
            t.command(*t.inbox.commands.popleft())
        t.service_stop()

    def prime(*decoders):
        deadline = time.monotonic() + 8
        while any(len(d.queue) < PRIME for d in decoders):
            if time.monotonic() > deadline or any(d.finished and len(d.queue) < PRIME for d in decoders):
                raise AssertionError("One decoder did not prime.")
            time.sleep(.01)

    try:
        for line in ("start a", "start b", "gain a 1", "gain b 1"):
            command(line)
        a, b = t.active()[0]
        prime(a, b)
        assert a.queue[0] == A and b.queue[0] == B
        out = bytearray(BLOCK_BYTES)
        m = Mixer()

        def render():
            assert m.render(*t.active(), out, FRAMES)

        render()
        render()
        assert out == pcm(1000, 1000)
        command("station a " + root + "/New?ID=MiXeD")
        assert t.active() == ((None, b), .5, (0., 1.))
        render()
        assert out[-4:] == struct.pack("<hh", -500, 2000)
        render()
        assert out == pcm(-500, 2000)
        t.closing[0].join(3)
        command("start a")
        c, unchanged = t.active()[0]
        assert unchanged is b and c is not a
        prime(c)
        assert c.queue[0] == C
        render()
        assert out == pcm(-500, 2000)
        command("gain a 1")
        render()
        render()
        assert out == pcm(-250, 1750)
        command("stop a")
        assert t.active() == ((None, b), .5, (0., 1.))
        render()
        render()
        assert out == pcm(-500, 2000)
        print("FFmpeg HTTP loopback: case-sensitive station swap, explicit muted start, and STOP leave B uninterrupted.")
    finally:
        t.close()
        server.shutdown()
        server.server_close()
        thread.join()


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--ffmpeg-loopback", action="store_true", help="use two local HTTP fixture streams")
    args = p.parse_args()
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(RadioTests)
    if not unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful():
        raise SystemExit(1)
    if args.ffmpeg_loopback:
        if not __debug__:
            raise RuntimeError("Run integration assertions without Python optimization.")
        ffmpeg_loopback()
