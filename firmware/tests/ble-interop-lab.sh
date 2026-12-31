#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# No device or RF needed. Supply a prepared Dinghy checkout and pinned router.
set -eu
package=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
dinghy=$(cd "${1:?Supply prepared Dinghy checkout}" && pwd)
router=$(cd "${2:?Supply pinned fm1-audio-router checkout}" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$dinghy"
for suite in advanced access; do
    cc -DMDMA_BLE_INTEROP_LAB=1 -O1 -std=gnu11 -fsanitize=undefined,address \
        -fno-sanitize-recover -Ifirmware/src "$package/tests/test-$suite.c" -lm -o "$tmp/$suite"
    "$tmp/$suite"
done
cc -DMDMA_BLE_INTEROP_LAB=1 -O2 -Ifirmware/hal -Ifirmware/src -Ifirmware/gen \
    "$package/tests/test-midi.c" -o "$tmp/midi"
"$tmp/midi"
"$package/tests/ble-midi.sh" "$router"
