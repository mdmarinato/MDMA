#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
root=$(CDPATH= cd -- "$here/../.." && pwd)
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/tools" "$tmp/firmware/src"
cp "$root/firmware/tools/mdma_mix_tables.py" "$tmp/tools/"
python3 "$tmp/tools/mdma_mix_tables.py"
cc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie -I"$tmp/firmware/src" "$here/test_packed_mix.c" -o "$tmp/test"
ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0} "$tmp/test"
