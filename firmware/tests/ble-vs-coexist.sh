#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Uses the real prepared USB TX functions, actual pinned ATT/link stack, fake
# endpoint registers and fake RF. No USB device, browser, flash or network.
set -eu
package=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
dinghy=$(cd "${1:?Supply prepared Dinghy checkout}" && pwd)
router=$(cd "${2:?Supply pinned fm1-audio-router checkout}" && pwd)
revision=$(sed -n 's/^revision=//p' "$package/prepare-dinghy.sh")
test "$(git -C "$dinghy" rev-parse HEAD)" = "$revision"
revision=$(sed -n 's/^ROUTER_REV = "\([^"]*\)"/\1/p' "$package/build.py")
test "$(git -C "$router" rev-parse HEAD)" = "$revision"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cc -std=gnu11 -O2 -DMDMA_BLE_INTEROP_LAB=1 -I"$package/src" -I"$dinghy/firmware/src"     "$package/tests/test-ble-vs-render.c" -lm -o "$tmp/render"
"$tmp/render" > "$tmp/plain.pcm" 2> "$tmp/plain-counts"
"$tmp/render" visual > "$tmp/visual.pcm" 2> "$tmp/visual-counts"
cmp "$tmp/plain.pcm" "$tmp/visual.pcm"
test "$(cut -d' ' -f1-2 "$tmp/plain-counts")" = "$(cut -d' ' -f1-2 "$tmp/visual-counts")"
echo "Native BLE-clock render remains PCM-identical with active VS observer"
cat "$tmp/plain-counts" "$tmp/visual-counts"
git -C "$router" archive "$revision" src/bt/ble src/tests/bt/ble_stack_test.c | tar -x -C "$tmp"
python3 "$package/tests/ble-att-fixture.py" "$tmp/src/tests/bt/ble_stack_test.c"
python3 "$package/tests/ble-vs-fixture.py" "$tmp/src/tests/bt/ble_stack_test.c" "$dinghy" "$package/src"
cc -std=c11 -O1 -DBLE_LL_ENC=1 -DBLE_SMP_LEGACY=1 -I"$package/src" \
    "$tmp/src/tests/bt/ble_stack_test.c" -o "$tmp/stack"
"$tmp/stack"
