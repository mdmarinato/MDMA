# SPDX-License-Identifier: GPL-3.0-only
"""Generate the read-only HTTP response and add the pinned raw TCP port."""
from pathlib import Path
import shutil
import subprocess

HERE = Path(__file__).resolve().parent
REVISION = "77dcd25a72509eb83f72b033d219b1d40cd8eb95"  # lwIP 2.2.1


def prepare(source):
    base = source / "lwip"
    subprocess.run(["git", "init", "--quiet", base], check=True)
    subprocess.run(["git", "fetch", "--quiet", "--depth=1", "--no-tags",
                    "https://github.com/lwip-tcpip/lwip.git", REVISION], cwd=base, check=True)
    subprocess.run(["git", "checkout", "--quiet", "--detach", REVISION], cwd=base, check=True)
    shutil.copytree(HERE, source / "hub", ignore=shutil.ignore_patterns("__pycache__"))
    page = (HERE / "index.html").read_bytes()
    response = (b"HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\n"
                b"Cache-Control: no-store\r\nReferrer-Policy: no-referrer\r\n"
                b"X-Frame-Options: DENY\r\nConnection: close\r\n"
                b"Content-Length: %d\r\n\r\n" % len(page)) + page
    if len(response) > 24 * 480:
        raise ValueError("Hub page exceeds one TCP send window")
    (source / "hub/page.h").write_text("static const unsigned char page_response[]={" +
                                       ",".join(map(str, response)) + "};\n")


if __name__ == "__main__":
    import sys
    prepare(Path(sys.argv[1]))
