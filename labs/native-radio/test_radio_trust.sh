#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Source-only test with pinned BearSSL. Usage: test_radio_trust.sh BEARSSL [TOOLCHAIN]
# Optional target compile measures ABI/code, not hardware entropy or clock.
set -eu
test "$#" -ge 1 && test "$#" -le 2
bear=$(CDPATH= cd -- "$1" && pwd)
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
root=$(CDPATH= cd -- "$here/../.." && pwd)
test "$(git -C "$bear" rev-parse HEAD)" = 8ef7680081c61b486622f2d983c0d3d21e83caad
test -z "$(git -C "$bear" status --porcelain)"
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
make -C "$bear" -j4 >"$tmp/build.log" 2>&1 || { tail -30 "$tmp/build.log"; exit 1; }
cc -std=c11 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover \
    -I "$bear/inc" "$here/test_radio_trust.c" "$bear/build/libbearssl.a" -o "$tmp/test"
ASAN_OPTIONS=detect_leaks=0 "$tmp/test"
if [ "$#" = 2 ]; then
    tc=$(CDPATH= cd -- "$2" && pwd)
    cat >"$tmp/trust-probe.c" <<'SOURCE'
#include "radio_trust.h"
RadioClock trust_clock __attribute__((section(".pool"),aligned(4)));
RadioEntropyHealth trust_health __attribute__((section(".pool"),aligned(4)));
RadioSeedMaterial trust_seed __attribute__((section(".pool"),aligned(4)));
int trust_anchor(int ok,uint32_t b,uint32_t d,uint32_t s,uint32_t ms){return rt_clock_anchor(&trust_clock,ok,b,d,s,ms);}
int trust_get(uint32_t b,uint32_t ms,uint32_t *d,uint32_t *s){return rt_clock_get(&trust_clock,b,ms,d,s);}
int trust_seed_make(int ok,RadioWordSource read,void *ctx){return rt_seed_material(&trust_health,ok,read,ctx,&trust_seed);}
int trust_reset(int ok){return rt_entropy_reset(&trust_health,ok);}
SOURCE
    "$tc/pi32v2/bin/clang" -target pi32v2 -Os -ffreestanding -fno-builtin -ffunction-sections -fdata-sections \
        -Werror=implicit-function-declaration -I "$root/firmware/hub/freestanding" -I "$bear/inc" -I "$here" \
        -c "$tmp/trust-probe.c" -o "$tmp/probe.o"
    "$tc/common/bin/objdump" -h "$tmp/probe.o" >"$tmp/sections"
    python3 - "$tmp/sections" <<'PY'
import pathlib,re,sys
s=pathlib.Path(sys.argv[1]).read_text()
code=sum(int(x,16) for x in re.findall(r'^\s*\d+\s+\.(?:text|rodata)(?:\.[^ ]+)?\s+([\da-f]+)\s',s,re.M))
pool=int(re.search(r'^\s*\d+\s+\.pool\s+([\da-f]+)\s',s,re.M).group(1),16)
print(f"Trust handoff target compile: {code} B unlinked code/rodata, {pool} B pool; no qualified physical source")
PY
fi
