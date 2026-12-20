#!/bin/sh
set -eu

package=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
revision=ea1b6bf5973b11f9b4b806d08155602aaa0b505e

if [ "$#" -ne 1 ]; then
    echo "Usage: $0 <new-dinghy-directory>" >&2
    exit 2
fi
if [ -e "$1" ] || [ -L "$1" ]; then
    echo "Choose a new directory for the Dinghy checkout." >&2
    exit 2
fi

git init --quiet "$1"
cd "$1"
git fetch --quiet --depth=1 https://github.com/zvenson/dinghy.git "$revision"
git checkout --quiet --detach FETCH_HEAD
git apply "$package/patches/dinghy.patch"
git apply "$package/patches/usb.patch"
git apply "$package/patches/fault-report.patch"
git apply "$package/patches/lcd-st7789v.patch"
cp "$package"/src/*.c "$package"/src/*.h firmware/src/
cp "$package"/tools/*.py "$package"/tools/*.cjs tools/
node tools/mdma_patterns.cjs "$package/stable-v0.5.html"
python3 tools/mdma_lead_tables.py
python3 tools/mdma_mix_tables.py
node tools/mdma_splash.cjs
