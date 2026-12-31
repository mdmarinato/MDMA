#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Virtual USB endpoint, real prepared ring/encoder and LittleSeed decoder.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
d=$(cd "${1:?Prepared Dinghy}" && pwd)
s=$(cd "${2:?LittleSeed checkout}" && pwd)
rev=$(git -C "$s" rev-parse --verify "${3:?LittleSeed commit}^{commit}")
test "$(git -C "$d" rev-parse HEAD)" = "$(sed -n 's/^revision=//p' "$root/firmware/prepare-dinghy.sh")"
for f in dinghy.c mdma_usb_clock.h mdma_ble_clock.h mdma_qa.c mdma_panel.c mdma_groove.c mdma_access.h mdma_advanced_lcd.h mdma_glo_settings.h mdma_lcd.c mdma_sample_panel.h; do
    cmp "$root/firmware/src/$f" "$d/firmware/src/$f"
done
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
git -C "$s" archive "$rev" firmware/src | tar -x -C "$tmp"
printf 'LittleSeed USB receiver: %s\n' "$rev"
python3 - "$d/firmware/src" "$tmp/endpoint.h" <<'PY'
from pathlib import Path
import sys
src=Path(sys.argv[1])
def block(file,start,end):
    text=(src/file).read_text()
    assert text.count(start)==1
    a=text.index(start)
    return text[a:text.index(end,a)]
usb=block('usb.c','#define MQ 64u','/* ------------------------------------------------------- descriptors')
assert 'mo_r=mo_w;' in usb and 'usb_midi_session.ended' in usb
Path(sys.argv[2]).write_text(usb+block('platform.c','static void midi_send(uint32_t st','/* ---- the timer:')+
    block('dinghy.c','#include "mdma_usb_clock.h"','#endif\n\nstatic void midi_in(void)'))
PY
cc -std=gnu11 -O0 -fsanitize=undefined,address -fno-sanitize-recover -DMDMA_USB_LEAD_LAB=1 \
    -I"$d/firmware/src" -I"$d/firmware/hal" -I"$d/firmware/gen" -I"$tmp" \
    "$root/firmware/tests/test-usb-lead.c" -lm -o "$tmp/leader"
c++ -std=c++17 -O0 -I"$tmp/firmware/src" "$root/firmware/tests/test-usb-follow.cpp" -o "$tmp/peer"
for bpm in 60 120 240; do
    "$tmp/leader" "$bpm" >"$tmp/packets"
    "$tmp/peer" "$bpm" <"$tmp/packets"
done
cc -std=gnu11 -O0 -DMDMA_USB_LEAD_LAB=1 -I"$d/firmware/src" \
    "$root/firmware/tests/test-usb-lead-panel.c" -lm -o "$tmp/panel"
"$tmp/panel"
