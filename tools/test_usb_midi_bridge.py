#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Test the real bridge CLI via a process-local fake MIDI backend."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from usb_midi_bridge import Router

CLI = Path(__file__).with_name("usb_midi_bridge.py")
FAKE = """
import os
mode = os.getenv("FAKE_MODE")
def get_input_names():
    return ["AI", "BI"] if mode != "missing" else ["AI", "AI"]
def get_output_names():
    return ["AO", "BO"]
class Message:
    def __init__(self, data):
        self.data = data
    @classmethod
    def from_bytes(cls, data):
        return cls(data)
    def bytes(self):
        return self.data
class Port:
    closed = False
    calls = 0
    def __init__(self, name):
        self.name = name
    def __enter__(self):
        return self
    def __exit__(self, *exc):
        self.closed = True
        print("CLOSE", self.name)
    def send(self, msg):
        print("SEND", self.name, bytes(msg.bytes()).hex())
        if mode == "release-fail" and self.name == "BO" and msg.bytes()[0] == 0x80:
            raise IOError("simulated release failure")
    def iter_pending(self):
        self.calls += 1
        if self.calls == 1:
            data = (["903c40", "fa", "f8"] if self.name == "AI"
                    else ["903c40", "913e41", "fa", "f8"])
            return iter(Message(list(bytes.fromhex(m))) for m in data)
        if self.name == "AI":
            if mode == "disconnect":
                raise IOError("simulated cable loss")
            raise KeyboardInterrupt()
        return iter(())
def open_input(name):
    print("OPEN IN", name)
    return Port(name)
def open_output(name, autoreset=False):
    assert not autoreset
    print("OPEN OUT", name)
    return Port(name)
"""


class RouterTests(unittest.TestCase):
    def setUp(self):
        self.trace = []
        self.now = 0
        self.router = Router("a", lambda side, data: self.trace.append((side, data.hex())),
                             clock=lambda: self.now)

    def handle(self, side, message):
        return self.router.handle(side, bytes.fromhex(message))

    def test_clock_and_scope(self):
        for data in ("f8", "fa", "fb", "fc"):
            self.assertTrue(self.handle("a", data))
            self.assertFalse(self.handle("b", data))
        self.assertFalse(self.handle("a", "f07df7"))
        self.assertFalse(self.handle("a", "fe"))
        self.assertFalse(self.handle("a", "903c"))
        self.assertFalse(self.handle("a", "903cff"))
        self.assertTrue(self.handle("b", "c07f"))
        self.assertTrue(self.handle("b", "d040"))
        self.assertTrue(self.handle("a", "e00040"))
        self.assertEqual(self.router.stop(), [])
        self.assertFalse(self.handle("a", "f8"))

    def test_echo_expires_and_no_reflection(self):
        self.assertTrue(self.handle("a", "903c40"))
        self.assertFalse(self.handle("b", "903c40"))
        self.assertEqual(self.trace, [("b", "903c40")])
        self.assertTrue(self.handle("a", "903c40"))
        self.now = 0.021
        self.assertTrue(self.handle("b", "903c40"))
        self.assertEqual(self.trace[-1], ("a", "903c40"))

    def test_note_off_and_source_local_release(self):
        self.assertTrue(self.handle("a", "903c40"))
        self.assertTrue(self.handle("a", "903c00"))  # velocity-zero note-off
        self.assertTrue(self.handle("a", "913d40"))
        self.assertTrue(self.handle("b", "923e40"))
        self.assertTrue(self.handle("b", "b2407f"))
        self.assertTrue(self.handle("b", "b3017f"))  # CC1 not reset by panic
        self.assertEqual(self.router.stop(), [])
        self.assertEqual(self.trace[-3:], [("b", "813d00"), ("a", "b24000"), ("a", "823e00")])
        old = list(self.trace)
        self.assertEqual(self.router.stop(), [])
        self.assertEqual(self.trace, old)

    def test_shutdown_transport_ownership(self):
        for source, peer in (("a", "b"), ("b", "a")):
            for lead, tail, expected in (
                ("fa", "f8", 1), ("fb", "f8", 1), ("fa", "fc", 0),
                ("f8", "f8", 0), ("fb", "fa", 1),
            ):
                sent = []
                router = Router(source, lambda side, data: sent.append((side, data.hex())))
                self.assertFalse(router.handle(peer, b"\xfa"))
                self.assertTrue(router.handle(source, bytes.fromhex(lead)))
                self.assertTrue(router.handle(source, bytes.fromhex(tail)))
                self.assertFalse(router.handle(peer, b"\xfc"))
                before = len(sent)
                self.assertEqual(router.stop(), [])
                self.assertEqual(router.stop(), [])
                self.assertEqual(sent[before:], [(peer, "fc")] * expected)

    def test_failed_transport_writes_do_not_steal_cleanup(self):
        sent = []
        def write(side, data):
            sent.append((side, data.hex()))
            if data in (b"\xfa", b"\xfc"):
                raise IOError("transport unavailable")
        router = Router("a", write)
        with self.assertRaises(IOError):
            router.handle("a", b"\xfa")
        self.assertEqual(router.stop(), [])
        self.assertEqual(sent, [("b", "fa")])
        router = Router("a", write)
        router.handle("a", b"\xfb")
        router.handle("a", bytes.fromhex("933f40"))
        router.handle("b", bytes.fromhex("b1407f"))
        with self.assertRaises(IOError):
            router.handle("a", b"\xfc")
        self.assertEqual(router.stop(), ["a->b fc: transport unavailable"])
        self.assertEqual(sent[-3:], [("b", "fc"), ("b", "833f00"), ("a", "b14000")])
        self.assertEqual(router.stop(), [])

    def test_no_clock(self):
        router = Router("none", lambda side, data: self.fail("clock forwarded"))
        self.assertFalse(router.handle("a", b"\xf8"))
        self.assertFalse(router.handle("b", b"\xfa"))


class CliTests(unittest.TestCase):
    route_args = ["route", "--a-in", "AI", "--a-out", "AO", "--b-in", "BI",
                  "--b-out", "BO", "--clock-source", "a", "--thru-disabled"]

    def call(self, args, mode=""):
        with tempfile.TemporaryDirectory() as folder:
            Path(folder, "mido.py").write_text(FAKE, encoding="utf-8")
            env = dict(os.environ, PYTHONPATH=folder, FAKE_MODE=mode)
            return subprocess.run([sys.executable, str(CLI), *args], env=env,
                                  text=True, capture_output=True, timeout=5)

    def test_dry_run(self):
        result = self.call(["dry-run", "--clock-source", "b"])
        self.assertEqual(result.returncode, 0, result.stderr)
        evidence = json.loads(result.stdout)
        self.assertEqual(evidence["clock_source"], "b")
        self.assertFalse(evidence["hardware"])
        self.assertIn(["a", "f8"], evidence["trace"])
        self.assertNotIn(["b", "f8"], evidence["trace"])
        self.assertNotIn("OPEN", result.stdout)

    def test_list_only_no_open(self):
        result = self.call(["list"])
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(json.loads(result.stdout)["input"], ["AI", "BI"])

    def test_route_and_panic(self):
        for mode in ("", "disconnect", "release-fail"):
            with self.subTest(mode=mode):
                result = self.call(self.route_args, mode)
                self.assertEqual(result.returncode, 1 if mode else 0, result.stderr)
                sends = [line for line in result.stdout.splitlines() if line.startswith("SEND")]
                self.assertEqual(sends, ["SEND BO 903c40", "SEND BO fa", "SEND BO f8",
                                         "SEND AO 913e41", "SEND BO fc", "SEND BO 803c00", "SEND AO 813e00"])
                self.assertEqual(result.stdout.count("CLOSE "), 4)
                if mode == "release-fail":
                    self.assertIn("Release failed", result.stderr)

    def test_invalid_port_names_or_no_opt_in_fail_before_open(self):
        for args, mode in ((self.route_args, "missing"),
                           (self.route_args[:-1], ""),
                           ([], ""),
                           (self.route_args[:6] + ["AI"] + self.route_args[7:], "")):
            result = self.call(args, mode)
            self.assertNotEqual(result.returncode, 0)
            self.assertNotIn("OPEN", result.stdout)


if __name__ == "__main__":
    unittest.main()
