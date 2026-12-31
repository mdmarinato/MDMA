#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
root=$(CDPATH= cd -- "$here/../.." && pwd)
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/firmware/src";cd "$tmp"
node "$root/firmware/tools/mdma_splash.cjs"
cc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie -I firmware/src -I "$root/firmware/src" "$here/test_packed_splash.c" -o "$tmp/test"
ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0} "$tmp/test"
for variant in stock packed; do
    flags=
    if [ "$variant" = packed ]; then flags=-DMDMA_PACKED_SPLASH_LAB=1; fi
    cc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie $flags -I firmware/src -I "$root/firmware/src" "$here/test_packed_splash_render.c" -o "$tmp/render"
    ASAN_OPTIONS=detect_leaks=0 "$tmp/render" >"$variant.trace"
done
cmp stock.trace packed.trace
printf 'Actual boot display geometry/color trace byte exact across all 10 stages (%s bytes)\n' "$(wc -c <packed.trace)"
