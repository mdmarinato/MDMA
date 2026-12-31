#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Extract the exact native MIDI main-loop dispatch into the panel host fixture."""
from pathlib import Path
import sys
source = Path(sys.argv[1]).read_text()

def take(start, end):
    assert source.count(start) == 1, start
    a = source.index(start)
    return source[a:source.index(end, a)].strip()

pieces = [
    take("static struct {\n    uint32_t inc;", "static volatile uint32_t bend_q16"),
    take("static const uint32_t INC_C9[12]", "static int quiet(void)"),
    take("static uint32_t midi_src, clk_n", "static unsigned qa_clock_count"),
    take("static void qa_midi(uint32_t src", "/* A confirmed end of the USB session"),
    take("static void midi_usb_session_lost(void)", "#if MDMA_BLE_INTEROP_LAB && defined(MDMA_TARGET)\n/* Foreground only."),
    take("static void midi_in(void)", "static void app_idle(void)"),
    "static void fixture_melody_tx(void) {\n" + take("static uint32_t seen_event[5];", "        if (!qa_save_pending)") + "\n}",
]
Path(sys.argv[2]).write_text("\n\n".join(pieces) + "\n")
