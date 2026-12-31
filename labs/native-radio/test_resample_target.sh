#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Actual pinned PI32 code generation only, not a target timing claim.
set -eu
test "$#" = 1
tc=$(CDPATH= cd -- "$1" && pwd)
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
root=$(CDPATH= cd -- "$here/../.." && pwd)
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
cat >"$tmp/compare.c" <<'C'
#include "resample.h"
int16_t old_lerp(int16_t a,int16_t b,uint32_t phase)
{
    int64_t num=(int64_t)((int)b-(int)a)*phase;
    return (int16_t)((int64_t)a+(num+(num<0?-(RS_TARGET/2):(RS_TARGET/2)))/RS_TARGET);
}
int16_t new_lerp(int16_t a,int16_t b,uint32_t phase){return rs_lerp(a,b,phase);}
C
"$tc/pi32v2/bin/clang" -target pi32v2 -Os -ffreestanding -fno-builtin \
    -I "$here" -I "$root/firmware/hub/freestanding" "$tmp/compare.c" -c -o "$tmp/compare.o"
"$tc/common/bin/objdump" -t "$tmp/compare.o" >"$tmp/symbols"
"$tc/common/bin/objdump" -d "$tmp/compare.o" >"$tmp/dis"
python3 - "$tmp" <<'PY'
import pathlib,re,sys
p=pathlib.Path(sys.argv[1])
sym=(p/"symbols").read_text()
s={m[2]:int(m[1],16) for m in re.finditer(r"\.text\s+([0-9a-f]+)\s+(old_lerp|new_lerp)$",sym,re.M)}
assert s["new_lerp"]<s["old_lerp"],s
dis=(p/"dis").read_text()
old,new=dis.split("old_lerp:",1)[1].split("new_lerp:",1)
assert re.search(r"r\d+_r\d+ / r\d+ \(s\)",old)
assert re.search(r"r\d+ / r\d+ \(u\)",new)
assert not re.search(r"r\d+_r\d+ /",new)
print("PI32 exact wrapper instruction bytes:",s,"old signed wide divide, new unsigned word divide; not elapsed cycles")
PY
