#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Offline media-path test with the release dependency. No physical radio.
set -eu
router=$(cd "${1:?Supply pinned fm1-audio-router checkout}" && pwd)
cd "$(dirname "$0")"
revision=$(sed -n 's/^ROUTER_REV = "\([^"]*\)"/\1/p' ../build.py)
test "$(git -C "$router" rev-parse HEAD)" = "$revision"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
git -C "$router" archive "$revision" src/bt/br | tar -x -C "$tmp"
br="$tmp/src/bt/br"
# Extract the production media code only. The surrounding link state and
# final packet queue are stubbed. No controller or pairing code is invoked.
awk '/^#if FELUCCA_BT_AUDIO .*the media channel:/{on=1}
     /^static void ba_sdps_in/{exit}
     on' "$br/bt_acl.c" > "$tmp/media.h"
cc -std=gnu11 -O2 -fwrapv -fno-strict-aliasing -I"$br" -I"$br/sbc_dec" -I"$tmp" \
    test-bluetooth-out.c "$br"/sbc_dec/*.c -lm -o "$tmp/source"
"$tmp/source"
cc -std=c11 -Wall -Wextra -Werror test-bluetooth-role.c -o "$tmp/role"
"$tmp/role"

# Optional object-only device probe. Compile the production source driver. Do not generate a .fwsc.
if [ -n "${JIELI_TOOLCHAIN:-}" ]; then
    src="$tmp/src"
    git -C "$router" archive "$revision" src/bsp/chip src/bt/ble src/include src/device | tar -x -C "$tmp"
    cp "$src/bsp/chip/ble_rf_tables_v15.h" "$tmp/ble_rf_tables.h"
    python3 ../tools/mdma_bt_vectors.py "$tmp"
    "$JIELI_TOOLCHAIN/pi32v2/bin/cc" -Os -ffunction-sections -fno-builtin -Wall \
        -Wno-unused-function -Werror=implicit-function-declaration -I"$src/bsp/tx" -I"$src/bsp/chip" \
        -I"$src/include" -I"$src/device" -fdata-sections -I"$src/bt/ble" -I"$br" \
        -fwrapv -I../src -I"$tmp" -DMDMA_NETWORK=1 -DMDMA_BT_TX=1 -c ../src/mdma_bluetooth_tx.c -o "$tmp/out.o"
    "$JIELI_TOOLCHAIN/common/bin/objdump" -h "$tmp/out.o" > "$tmp/sections"
    python3 - "$tmp/sections" <<'PY'
import collections
import sys
sizes = collections.Counter()
with open(sys.argv[1]) as sections:
    for row in sections:
        cols = row.split()
        if len(cols) >= 4 and cols[0].isdigit() and cols[1].startswith("."):
            sizes[cols[1].split(".")[1]] += int(cols[2], 16)
print("PI32v2 source object before section GC")
for kind in ("text", "rodata", "bss", "data", "pool"):
    print(f"  {kind:7} {sizes[kind]:6} bytes")
PY
fi
