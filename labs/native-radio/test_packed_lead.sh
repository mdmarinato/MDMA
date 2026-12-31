#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
root=$(CDPATH= cd -- "$here/../.." && pwd)
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/tools" "$tmp/firmware/src"
cp "$root/firmware/tools/mdma_lead_tables.py" "$tmp/tools/"
python3 "$tmp/tools/mdma_lead_tables.py"
cc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=undefined,address -no-pie -I "$tmp/firmware/src" "$here/test_packed_lead.c" -o "$tmp/test"
ASAN_OPTIONS=detect_leaks=0 "$tmp/test"
# Actual original lead render and state trajectory; compare raw outputs.
for mode in default alien offset sync band linear; do
  for city in 0 1 2; do
    if [ "$mode" != default ] && [ "$city" != 0 ]; then continue; fi
    if [ "$mode" = default ] && [ "$city" = 0 ]; then
      cc -O2 -I "$tmp/firmware/src" -I "$root/firmware/src" "$root/firmware/tests/lead-reference.c" -o "$tmp/stock"
      cc -O2 -DMDMA_PACKED_LEAD_LAB=1 -I "$tmp/firmware/src" -I "$root/firmware/src" "$root/firmware/tests/lead-reference.c" -o "$tmp/packed"
    fi
    "$tmp/stock" "$city" "$mode" >"$tmp/stock.csv"
    "$tmp/packed" "$city" "$mode" >"$tmp/packed.csv"
    cmp "$tmp/stock.csv" "$tmp/packed.csv"
    echo "Actual lead render city=$city mode=$mode: 220500 samples/state exact"
  done
done
