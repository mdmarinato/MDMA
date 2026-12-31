#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Candidate host qualification and actual pinned compile-only footprint.
set -eu
test "$#" = 1
tc=$(CDPATH= cd -- "$1" && pwd)
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
root=$(CDPATH= cd -- "$here/../.." && pwd)
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
python3 - "$here/resample_antialias.h" <<'PY'
import math,pathlib,re,sys
N=31;mid=N//2;fc=20500
a=[(2*fc/48000 if k==mid else math.sin(2*math.pi*fc/48000*(k-mid))/(math.pi*(k-mid)))*(.54-.46*math.cos(2*math.pi*k/(N-1))) for k in range(N)]
s=sum(a);q=[round(x/s*32768) for x in a];q[mid]+=32768-sum(q)
actual=[int(x) for x in re.search(r"raa_q15\[16\]=\{([^}]+)\}",pathlib.Path(sys.argv[1]).read_text())[1].split(",")]
assert q[:16]==actual and q==q[::-1] and sum(q)==32768 and sum(abs(x) for x in q)==61736
print("Exact Hamming/Q15 candidate coefficients verified")
PY
cc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover -no-pie "$here/test_antialias.c" -lm -o "$tmp/test"
ASAN_OPTIONS=detect_leaks=0 "$tmp/test"
cat >"$tmp/probe.c" <<'C'
#include "resample_antialias.h"
RadioAA candidate __attribute__((section(".pool")));
int begin(unsigned hz,unsigned ch){return raa_begin(&candidate,hz,ch);}
size_t push(const int16_t *p,size_t n,RsFrameSink cb,void *ctx){return raa_push(&candidate,p,n,cb,ctx);}
int finish(RsFrameSink cb,void *ctx){return raa_finish(&candidate,cb,ctx);}
C
"$tc/pi32v2/bin/clang" -target pi32v2 -Os -ffreestanding -fno-builtin -ffunction-sections \
   -I "$here" -I "$root/firmware/hub/freestanding" "$tmp/probe.c" -c -o "$tmp/probe.o"
"$tc/common/bin/objdump" -t "$tmp/probe.o" >"$tmp/symbols"
"$tc/common/bin/objdump" -h "$tmp/probe.o" >"$tmp/sections"
python3 - "$tmp" <<'PY'
import pathlib,re,sys
p=pathlib.Path(sys.argv[1]);sym=(p/"symbols").read_text();sec=(p/"sections").read_text()
size=int(re.search(r"\.pool\s+([0-9a-f]+)\s+candidate$",sym,re.M)[1],16)
code=sum(int(x,16) for x in re.findall(r"^\s*\d+\s+\.(?:text|rodata)(?:\.[^ ]+)?\s+([0-9a-f]+)\s",sec,re.M))
print(f"PI32 unlinked candidate state {size} B; text/rodata {code} B; no target timing or integration")
assert size<=192 and code<1600
PY
