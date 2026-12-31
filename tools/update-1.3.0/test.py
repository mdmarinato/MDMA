#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import json
import runpy
import re
import tempfile
import subprocess
import sys

root = Path(__file__).resolve().parent
script = root / 'mdma-1.3.0.py'
html = (root / 'mdma-1.3.0.html').read_text()
module = runpy.run_path(str(script))
edits = module['EDITS']
before = (root.parents[1] / 'downloads/v1.2.9/mdma-1.2.9.fwsc').read_bytes()
after = module['update'](before)
assert len(edits) == 18 and len(before) == len(after) == 612252
assert dict(json.loads(re.search(r'const changes=(.+);', html)[1])) == edits
assert all(module[k] in html for k in ('BASE','TARGET'))
assert {i:v for i,v in enumerate(after) if before[i] != v} == edits
# Pinned FM-1 packer. The first 20 marker bytes precede the flash area.
flash = 0x400 + 20
app = flash + 0x4000
config = app + 0x120 + 0x8dfbc
assert before[flash:app] == after[flash:app]  # includes the complete SPL
assert before[config:] == after[config:]     # both settings files and the loader
assert all(i < flash or app <= i < config for i in edits)
for bad in (before[:-1], bytes(len(before)), after):
    try:
        module['update'](bad)
    except ValueError:
        continue
    raise AssertionError('invalid input accepted')
with tempfile.TemporaryDirectory() as temp:
    old = Path(temp)/'mdma-1.2.9.fwsc'
    old.write_bytes(before)
    cmd = [sys.executable, str(script), str(old)]
    subprocess.run(cmd, check=True)
    assert subprocess.run(cmd, capture_output=True).returncode != 0
    assert old.read_bytes() == before
    assert (old.parent/'mdma-1.3.0.fwsc').read_bytes() == after
if len(sys.argv)>1:
    assert Path(sys.argv[1]).read_bytes() == after
print('18 edits, exact SHA-256, untouched SDK/loader ranges, bad input and overwrite checks passed')
