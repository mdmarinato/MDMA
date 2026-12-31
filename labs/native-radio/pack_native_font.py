#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Opt-in, exact one-bit representation of the pinned prepared small font.

Only disposable prepared input is modified; never edits the upstream
checkout, stores a generated font in this repository or changes FONT_L.
The source font is Terminus, SIL OFL 1.1 (upstream assets/fonts/Terminus-LICENSE.txt).
"""
from hashlib import sha256
from pathlib import Path
import re

FONT_SHA = "ce47ea8e3c8bd7dd40aa5862918c98436201ef4cd29b6f82399c45ff7fdc5119"
GFX_SHA = "ae52d4e854c2c81a2ea7892807c771fc228103391a186ceb1201e2faf1efa74e"
DRAW = """        gd = f->data + f->off[gi];
        for (gy = 0; gy < f->h; gy++)"""
PACK_DRAW = """        gd = f->data + f->off[gi];
        if (f == &FONT_S) {
            for (gy = 0; gy < f->h; gy++)
                for (gx = 0; gx < w; gx++) {
                    uint32_t bit = gy * w + gx;
                    if (gd[bit / 8u] & (128u >> (bit & 7u)))
                        cv_pset(x - f->pad + (int32_t)gx, y + (int32_t)gy, ramp[15]);
                }
            x += f->adv[gi];
            continue;
        }
        for (gy = 0; gy < f->h; gy++)"""


def pack_font(source: Path):
    font = source / "firmware/gen/felucca_font.h"
    gfx = source / "firmware/src/gfx.c"
    old_font, old_gfx = font.read_bytes(), gfx.read_bytes()
    if sha256(old_font).hexdigest() != FONT_SHA or sha256(old_gfx).hexdigest() != GFX_SHA:
        raise ValueError("Only the exact pinned unmodified prepared font/renderer are supported")
    text, draw = old_font.decode(), old_gfx.decode()
    data = re.search(r"static const uint8_t FONT_S_DATA\[9120\] = \{(.*?)\};", text, re.S)
    offsets = re.search(r"static const uint16_t FONT_S_OFF\[95\] = \{(.*?)\};", text, re.S)
    widths = re.search(r"static const uint8_t FONT_S_BW\[95\] = \{(.*?)\};", text, re.S)
    assert data and offsets and widths
    old = bytes(int(x, 16) for x in re.findall(r"0x[0-9a-f]+", data[1]))
    off = [int(x) for x in re.findall(r"\d+", offsets[1])]
    bw = [int(x) for x in re.findall(r"\d+", widths[1])]
    # 95 fixed 12x16 glyphs, originally two alpha nibbles per byte.
    assert len(old)==9120 and off==list(range(0,9120,96)) and bw==[12]*95
    bits = [n for b in old for n in (b >> 4,b & 15)]
    assert set(bits)=={0,15}
    packed = bytes(sum((bits[i+k]//15) << (7-k) for k in range(8))
                   for i in range(0,len(bits),8))
    restored=[15*((b>>(7-k))&1) for b in packed for k in range(8)]
    assert len(packed)==2280 and bits==restored
    lines = ["    " + ", ".join(f"0x{b:02x}" for b in packed[i:i+24]) + ","
             for i in range(0,len(packed),24)]
    packed_data="static const uint8_t FONT_S_PACKED_DATA[2280] = {\n"+"\n".join(lines)+"\n};"
    # Replace from right to left, then the exact initializer reference.
    text=text[:offsets.start(1)] + ", ".join(str(x//4) for x in off) + text[offsets.end(1):]
    text=text[:data.start()] + packed_data + text[data.end():]
    assert text.count("FONT_S_DATA")==1
    text=text.replace("FONT_S_DATA","FONT_S_PACKED_DATA")
    assert draw.count(DRAW)==1
    draw=draw.replace(DRAW,PACK_DRAW)
    font.write_text(text)
    gfx.write_text(draw)
    return {"original_alpha_bytes":len(old),"packed_alpha_bytes":len(packed),
            "pixel_alpha_values_verified":len(bits),"font_sha256":sha256(font.read_bytes()).hexdigest(),
            "gfx_sha256":sha256(gfx.read_bytes()).hexdigest()}
