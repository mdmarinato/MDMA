#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Run with the same offline checkout as bluetooth-out.sh. Neither test uses RF.
set -eu
router=$(cd "${1:?Supply pinned fm1-audio-router checkout}" && pwd)
cd "$(dirname "$0")"
revision=$(sed -n 's/^ROUTER_REV = "\([^"]*\)"/\1/p' ../build.py)
test "$(git -C "$router" rev-parse HEAD)" = "$revision"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
git -C "$router" archive "$revision" src/bt/ble src/tests/bt/ble_stack_test.c | tar -x -C "$tmp"
cc -std=c11 -O1 -fsanitize=address,undefined -fno-sanitize-recover \
    -I"$tmp/src/bt/ble" test-ble-midi.c -o "$tmp/stock-input"
"$tmp/stock-input"
cc -DMDMA_BLE_INTEROP_LAB=1 -std=c11 -O1 -fsanitize=address,undefined -fno-sanitize-recover \
    -I"$tmp/src/bt/ble" test-ble-midi.c -o "$tmp/input"
"$tmp/input"
python3 ble-att-fixture.py "$tmp/src/tests/bt/ble_stack_test.c"
cc -std=c11 -O1 -DBLE_LL_ENC=1 -DBLE_SMP_LEGACY=1 -I../src \
    "$tmp/src/tests/bt/ble_stack_test.c" -o "$tmp/stack"
"$tmp/stack"
