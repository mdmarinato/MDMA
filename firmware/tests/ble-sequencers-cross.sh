#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Rehearse actual committed LittleSeed sequencer TX/clock and native FM-1
# output in both role directions, using only local host fixtures.
set -eu
package=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
router=$(cd "${1:?Supply pinned fm1-audio-router checkout}" && pwd)
seed=$(cd "${2:?Supply LittleSeed checkout}" && pwd)
dinghy=$(cd "${3:?Supply prepared Dinghy checkout}" && pwd)
seed_rev=${4:?Supply exact LittleSeed native-note TX commit}
revision=$(sed -n 's/^revision=//p' "$package/prepare-dinghy.sh")
test "$(git -C "$dinghy" rev-parse HEAD)" = "$revision"
revision=$(sed -n 's/^ROUTER_REV = "\([^"]*\)"/\1/p' "$package/build.py")
test "$(git -C "$router" rev-parse HEAD)" = "$revision"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp/router" "$tmp/seed"
git -C "$router" archive "$revision" src/bt/ble | tar -x -C "$tmp/router"
git -C "$seed" archive "$seed_rev" Makefile firmware/src tools/factory.cpp | tar -x -C "$tmp/seed"
printf 'LittleSeed sequencer/codec commit: %s\n' "$(git -C "$seed" rev-parse "$seed_rev")"
make -s -C "$tmp/seed" build/factory_data.h
python3 "$package/tests/ble-native-fixture.py" "$package/src/dinghy.c" "$tmp/mdma-native-dispatch.h"
cc -std=gnu11 -O1 -fsanitize=address,undefined -fno-sanitize-recover -DMDMA_BLE_INTEROP_LAB=1 \
    -I"$package/src" -I"$dinghy/firmware/src" -I"$tmp" -I"$tmp/router/src/bt/ble" \
    -c "$package/tests/test-ble-native-notes.c" -o "$tmp/mdma.o"
s="$tmp/seed/firmware/src"
c++ -std=c++17 -O1 -fsanitize=address,undefined -fno-sanitize-recover -I"$s" -I"$tmp/seed/build" \
    "$package/tests/test-ble-sequencers.cpp" "$tmp/mdma.o" "$s/studio.cpp" "$s/session.cpp" "$s/terminal.cpp" "$s/drone.cpp" "$s/key_analysis.cpp" -lm -o "$tmp/seq"
"$tmp/seq" ls-leads
"$tmp/seq" mdma-leads
