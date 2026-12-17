#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Refresh the offline module in the standalone City Designer HTML."""
import base64
import gzip
import re
import sys
from pathlib import Path

html = Path(__file__).resolve().parents[2] / "docs/backup.html"
module = Path(sys.argv[1]).read_bytes()
if not module.startswith(b"\0asm"):
    raise SystemExit("Expected a WebAssembly module")
data = base64.b64encode(gzip.compress(module, mtime=0)).decode()
updated, n = re.subn(r"^const embeddedCore='.*';$", f"const embeddedCore='{data}';",
                     html.read_text(), flags=re.MULTILINE)
if n != 1:
    raise SystemExit("Expected one renderer in City Designer")
html.write_text(updated)
