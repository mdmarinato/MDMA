#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
root=$(CDPATH= cd -- "$here/../.." && pwd)
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/firmware/src";cd "$tmp"
node "$root/firmware/tools/mdma_patterns.cjs" "$root/firmware/stable-v0.5.html"
cc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=undefined -I firmware/src "$here/test_packed_melody.c" -o "$tmp/test"
"$tmp/test"
python3 "$root/firmware/tests/test-linked-memory.py"
