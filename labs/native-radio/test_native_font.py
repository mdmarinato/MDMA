#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Compare real upstream renderer for every byte value, both font sizes,
color, clipping and box alignment. No generated font data retained."""
import hashlib
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from pack_native_font import pack_font

HERE=Path(__file__).resolve().parent

def main():
    source=Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory() as tmp:
        work=Path(tmp)
        def copy(name):
            p=work/name
            for n in ("firmware/src/gfx.c","firmware/gen/felucca_font.h"):
                (p/n).parent.mkdir(parents=True,exist_ok=True)
                shutil.copyfile(source/n,p/n)
            return p
        stock=copy("stock")
        packed=copy("packed")
        evidence=pack_font(packed)
        try:
            pack_font(packed)
        except ValueError:
            pass
        else:
            raise AssertionError("packing a second time must refuse")
        for tree in (stock,packed):
            exe=tree/"render"
            subprocess.run(["cc","-std=c11","-O2","-fsanitize=address,undefined",
                            "-fno-sanitize-recover","-no-pie","-I",str(tree/"firmware/src"),
                            "-I",str(tree/"firmware/gen"),str(HERE/"test_native_font.c"),
                            "-o",str(exe)],check=True)
            with (tree/"render.bin").open("wb") as out:
                subprocess.run([str(exe)],stdout=out,check=True)
        a=(stock/"render.bin").read_bytes()
        b=(packed/"render.bin").read_bytes()
        assert a==b
        print(evidence)
        print(f"All 1,530 rendered glyph/geometry/color cases and six text boxes exact: {len(a)} bytes, SHA256 {hashlib.sha256(a).hexdigest()}")

if __name__=="__main__":main()
