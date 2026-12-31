#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie -I"$here/../../firmware/src" "$here/test_native_ui.c" -o "$tmp/test"
ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0} "$tmp/test"

cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover -no-pie -DMDMA_NATIVE_ISOLATED_BENCH=1 -I"$here/../../firmware/src" "$here/test_native_ui.c" -o "$tmp/isolated"
ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0} "$tmp/isolated"

cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover -no-pie -DMDMA_NATIVE_ONLY_LAB=1 -I"$here/../../firmware/src" "$here/test_native_ui.c" -o "$tmp/only"
ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0} "$tmp/only"
