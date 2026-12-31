#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
root=$(CDPATH= cd -- "$here/../.." && pwd)
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
cc -std=gnu11 -O1 -fsanitize=address,undefined -fno-sanitize-recover -DMDMA_NATIVE_TCP_FIXTURE -Dmain=mdma_mixer_test_main -I "$root/firmware/src" -c "$root/firmware/tests/test-network-native.c" -o "$tmp/mixer.o"
cc -std=c11 -O1 -fsanitize=address,undefined -fno-sanitize-recover -no-pie -I "$root/firmware/src" "$here/test_native_meter.c" "$tmp/mixer.o" -lm -o "$tmp/meter"
ASAN_OPTIONS=detect_leaks=0 "$tmp/meter"
