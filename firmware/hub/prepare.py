# SPDX-License-Identifier: GPL-3.0-only
"""Generate the read-only HTTP response and add the pinned raw TCP port."""
import base64
from pathlib import Path
import re
import struct
import tempfile
import zlib
import shutil
import subprocess

HERE = Path(__file__).resolve().parent
REVISION = "77dcd25a72509eb83f72b033d219b1d40cd8eb95"  # lwIP 2.2.1


def splash():
    """Draw the three original splash layers without shipping a second logo."""
    with tempfile.TemporaryDirectory() as tmp:
        header = Path(tmp) / "firmware/src/mdma_splash.h"
        header.parent.mkdir(parents=True)
        subprocess.run(["node", HERE.parent / "tools/mdma_splash.cjs"], cwd=tmp, check=True)
        art = header.read_text()
    rows = [bytearray(240) for _ in range(180)]
    for layer in ("ink", "title", "band"):
        runs = art.split(f"boot_{layer}[]={{", 1)[1].split("};", 1)[0]
        for x, y, packed in re.findall(r"\{(\d+),(\d+),(\d+)\}", runs):
            x, y, packed = int(x), int(y), int(packed)
            count = 1 + (packed & 31)
            if y < len(rows):
                rows[y][x:x+count] = bytes([packed >> 5]) * count

    def chunk(name, payload):
        return (struct.pack(">I", len(payload)) + name + payload +
                struct.pack(">I", zlib.crc32(name + payload)))

    pixels = b"".join(b"\0" + row for row in rows)
    # Favor short line runs without altering the original palette or pixels.
    png = zlib.compressobj(9, zlib.DEFLATED, 15, 9, zlib.Z_FILTERED)
    idat = png.compress(pixels) + png.flush()
    return (b"\x89PNG\r\n\x1a\n" +
            chunk(b"IHDR", struct.pack(">IIBBBBB", 240, len(rows), 8, 3, 0, 0, 0)) +
            chunk(b"PLTE", bytes.fromhex("000000 000000 faf8ff 5b00f1 30008e fff600 f81315")) +
            chunk(b"tRNS", b"\0") + chunk(b"IDAT", idat) + chunk(b"IEND", b""))


def page_response():
    html = (HERE / "index.html").read_bytes()
    if html.count(b"MDMA_SPLASH") != 1:
        raise ValueError("Missing splash slot")
    # Keep developer comments in source without spending the TCP send window
    # on them. This safe subset has no multiline JavaScript string literals.
    opening, script, closing = re.split(rb"(<script>|</script>)", html)[::2]
    if b"`" not in script:
        script = re.sub(rb"(?m)^[ \t]*//[^\n]*\n|^[ \t]+", b"", script)
        html = opening + b"<script>" + script + b"</script>" + closing
    html = html.replace(b"MDMA_SPLASH", base64.b64encode(splash()))
    # One GET, compressed on the build host. Fix time and OS in the gzip header.
    page = zlib.compressobj(9, zlib.DEFLATED, 31, 7)
    payload = bytearray(page.compress(html) + page.flush())
    payload[9] = 255
    response = (b"HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\n"
                b"Content-Encoding: gzip\r\nCache-Control: no-store\r\n"
                b"Referrer-Policy: no-referrer\r\nX-Frame-Options: DENY\r\n"
                b"Connection: close\r\nContent-Length: %d\r\n\r\n" % len(payload)) + payload
    if len(response) > 30 * 480:
        raise ValueError("Hub page exceeds one TCP send window")
    return response


def prepare(source):
    base = source / "lwip"
    subprocess.run(["git", "init", "--quiet", base], check=True)
    subprocess.run(["git", "fetch", "--quiet", "--depth=1", "--no-tags",
                    "https://github.com/lwip-tcpip/lwip.git", REVISION], cwd=base, check=True)
    subprocess.run(["git", "checkout", "--quiet", "--detach", REVISION], cwd=base, check=True)
    shutil.copytree(HERE, source / "hub", ignore=shutil.ignore_patterns("__pycache__"))
    response = page_response()
    (source / "hub/page.h").write_text("static const unsigned char page_response[]={" +
                                       ",".join(map(str, response)) + "};\n")


if __name__ == "__main__":
    import sys
    prepare(Path(sys.argv[1]))
