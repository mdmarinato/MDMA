# SPDX-License-Identifier: GPL-3.0-only
"""No MIDI ports opened. Simulate python-rtmidi's polling interface."""
from argparse import Namespace
import unittest
from unittest.mock import Mock, patch

from e5_deck_midi import Translator, run, pump


class DeckTests(unittest.TestCase):
    def test_sampler(self):
        for i in range(7):
            mapper = Translator(encoder=i)
            self.assertEqual(mapper.translate([191, 20, 1]), [176, 16+i, 65])
            self.assertEqual(mapper.translate([191, 20, 127]), [176, 16+i, 63])

    def test_mdj(self):
        mapper = Translator(learn_cc=20)
        for step in range(1, 128):
            self.assertEqual(mapper.translate([191, 20, 1]), [177, 20, step])
        self.assertIsNone(mapper.translate([191, 20, 1]))
        for step in reversed(range(127)):
            self.assertEqual(mapper.translate([191, 20, 127]), [177, 20, step])
        self.assertIsNone(mapper.translate([191, 20, 127]))

    def test_filter(self):
        for mapper in (Translator(encoder=4), Translator(learn_cc=20)):
            for msg in ([191, 20], [191, 20, 1, 1], [190, 20, 1], [191, 21, 1],
                        [240, 125, 247], [176, 20, 65], [177, 20, 1], [248]):
                self.assertIsNone(mapper.translate(msg))
            for value in set(range(256)) - {1, 127}:
                self.assertIsNone(mapper.translate([191, 20, value]))
            self.assertEqual(mapper.level, 0)

    def test_burst(self):
        src, dst = Mock(), Mock()
        src.get_message.side_effect = [([191, 20, 1], .01), ([191, 20, 127], .01),
                                       ([248], .01), None]
        pump(src, dst, Translator(encoder=0))
        dst.send_message.assert_called_once_with([176, 16, 63])
        src.get_message.side_effect = None
        src.get_message.return_value = ([191, 20, 1], .01)
        with self.assertRaises(RuntimeError):
            pump(src, dst, Translator(encoder=0))
        self.assertEqual(dst.send_message.call_count, 1)

    @patch("e5_deck_midi.time.monotonic", side_effect=[0, .3])
    def test_port_loss(self, clock):
        src, dst = Mock(), Mock()
        args = Namespace(input="A", output="B", sampler_encoder=0, mdj_cc=None)
        src.get_ports.side_effect = [["A", "A"], ["A"], []]
        dst.get_ports.return_value = ["B"]
        with self.assertRaises(ValueError):
            run(src, dst, args)
        src.open_port.assert_not_called()
        dst.open_port.assert_not_called()
        with patch("builtins.print"), self.assertRaises(ValueError):
            run(src, dst, args)
        src.close_port.assert_called_once()
        dst.close_port.assert_called_once()
        dst.send_message.assert_not_called()

    def test_profile(self):
        for args in ((None, None), (1, 2), (None, 120), (None, 0), (7, None)):
            with self.assertRaises(ValueError):
                Translator(*args)


if __name__ == "__main__":
    unittest.main()
