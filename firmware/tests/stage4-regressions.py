#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Run the optional Stage 4 offline tests against the exact Dinghy HAL pin."""
import argparse
import hashlib
from pathlib import Path
import re
import subprocess
import tempfile
import run

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--dinghy", required=True, type=Path,
                    help="existing read-only checkout of pinned Dinghy, without fetching")
args = parser.parse_args()
dinghy = args.dinghy.resolve()
pin = re.search(r"^revision=([a-f0-9]{40})$",
                (run.FW / "prepare-dinghy.sh").read_text(), re.M)[1]
head = subprocess.check_output(["git", "-C", dinghy, "rev-parse", "HEAD"], text=True).strip()
if head != pin:
    raise SystemExit("Dinghy checkout must match " + pin)
# Confirm the exact source rather than merely the checkout's HEAD.
for name in ("fm1_input.h", "fm1_flash_map.h", "fm1_cc.h", "fm1_time.h", "fm1_gpio.h"):
    rel = "firmware/hal/" + name
    actual = (dinghy / rel).read_bytes()
    expected = subprocess.check_output(["git", "-C", dinghy, "show", pin + ":" + rel])
    if actual != expected:
        raise SystemExit("Modified Dinghy source: " + rel)
    print(name, hashlib.sha256(actual).hexdigest(), flush=True)
# Test unpatched HAL only when MDMA's applied patches do not change these files.
for patch in (run.FW / "patches").glob("*.patch"):
    if re.search(r"^diff --git .*firmware/hal/(?:fm1_input|fm1_flash_map|fm1_cc|fm1_time|fm1_gpio)\.h",
                 patch.read_text(), re.M):
        raise SystemExit("HAL patch requires an updated fixture: " + patch.name)
with tempfile.TemporaryDirectory() as tmp:
    work = Path(tmp)
    run.generate(work)
    for name in ("stage4-encoder", "flash", "stage4-city", "stage4-preflight"):
        program = work / name
        subprocess.run(["cc", "-std=gnu11", "-O2", "-Werror=implicit-function-declaration",
                        "-Wno-int-to-pointer-cast", "-I", dinghy / "firmware/hal",
                        "-I", run.FW / "src", "-I", work / "firmware/src",
                        run.TESTS / ("test-" + name + ".c"), "-lm", "-o", program],
                       check=True)
        subprocess.run([program], check=True)
