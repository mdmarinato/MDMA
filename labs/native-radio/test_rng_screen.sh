#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie "$here/test_rng_screen.c" -o "$tmp/scan"
ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0} "$tmp/scan"
