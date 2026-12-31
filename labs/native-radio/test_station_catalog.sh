#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
python3 "$here/gen_station_presets.py" --check
cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover -no-pie -I"$here/../../firmware/src" "$here/test_station_catalog.c" -o "$tmp/catalog"
ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0} "$tmp/catalog"

cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover -no-pie -DMDMA_NATIVE_ISOLATED_BENCH=1 -I"$here/../../firmware/src" "$here/test_station_catalog.c" -o "$tmp/isolated"
ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0} "$tmp/isolated"
