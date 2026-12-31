#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build the stock package from the adjacent source directories."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent
IMAGE = "mdma-1.3.0.fwsc"
EXPECTED = "a404cb7c10bce4fee64705c964ec359c70f1f539e923322436f546022974c141"


def replace_block(path, start, after, change):
    text = path.read_text()
    first = text.index(start)
    last = text.index(after, first)
    path.write_text(text[:first] + change + text[last:])


def build():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("destination", type=Path, help="New file, never overwritten")
    parser.add_argument("--modified", action="store_true", help="Accept locally modified output")
    args = parser.parse_args()
    env = os.environ.copy()
    env["AC79_SDK"] = str(ROOT / "ac79")
    env["MDMA_SOURCES"] = str(ROOT)
    env.pop("DINGHY_DEFS", None)
    with tempfile.TemporaryDirectory(prefix="fm1-stock-") as scratch:
        app = Path(scratch) / "mdma"
        shutil.copytree(ROOT / "mdma", app)
        fw = app / "firmware"
        # Redirect only the three Git fetches. All source and patch processing
        # still comes from the tagged project, including the original packer.
        prepare = fw / "prepare-dinghy.sh"
        prepare.chmod(0o755)
        replace_block(prepare, "git init --quiet", "git apply", '''
cp -R "$MDMA_SOURCES/dinghy" "$1"
cd "$1"
chmod +x build.sh
git init --quiet
''')
        replace_block(fw / "build.py", '    subprocess.run(["git", "init"', "    # Retain the RC1", '''
    shutil.copytree(Path(os.environ["MDMA_SOURCES"]) / "router", root)
    subprocess.run(["git", "init", "--quiet", root], check=True)
''')
        replace_block(fw / "hub/prepare.py", '    subprocess.run(["git", "init"',
                      "    shutil.copytree(HERE,", '''
    import os
    shutil.copytree(Path(os.environ["MDMA_SOURCES"]) / "lwip", base)
''')
        subprocess.run([sys.executable, "firmware/build.py", "build", "--stage-release", "1.3.0"],
                       cwd=app, env=env, check=True)
        data = (app / "build" / IMAGE).read_bytes()
        digest = hashlib.sha256(data).hexdigest()
        print(digest, args.destination)
        if not args.modified and (len(data) != 612252 or digest != EXPECTED):
            raise SystemExit("Output differs from stock. Use --modified only for intentional changes.")
        with args.destination.open("xb") as stream:
            stream.write(data)


if __name__ == "__main__":
    build()
