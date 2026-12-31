#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Evaluate GPL-2.0-or-later libmad against minimp3 without vendoring/linking
# into MDMA. Source-only checkout. Usage: test_mad.sh TOOLCHAIN [LIBMAD_DIR]
set -eu
test "$#" -ge 1 && test "$#" -le 2
tc=$(CDPATH= cd -- "$1" && pwd)
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
root=$(CDPATH= cd -- "$here/../.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
rev=d6df2dd57747661e3562e22fd16dc410bec4ab0a
if [ "$#" -eq 2 ]; then src=$(CDPATH= cd -- "$2" && pwd); else
    src="$tmp/libmad"
    git init -q "$src"
    git -C "$src" fetch -q --depth=1 https://github.com/sezero/libmad.git "$rev"
    git -C "$src" checkout -q --detach FETCH_HEAD
fi
test "$(git -C "$src" rev-parse HEAD)" = "$rev"
test -z "$(git -C "$src" status --porcelain)"
# These declarations make undefined host-libc dependencies observable in
# target objects. No implementations, fake runtime or executable link.
mkdir "$tmp/headers" "$tmp/target" "$tmp/host"
cat > "$tmp/headers/stdlib.h" <<'HEADER'
#include <stddef.h>
void *malloc(size_t);
void *calloc(size_t,size_t);
void free(void *);
void abort(void);
HEADER
cat > "$tmp/headers/stdio.h" <<'HEADER'
int sprintf(char *,const char *,...);
HEADER
for f in bit fixed frame huffman layer12 layer3 stream synth timer; do
    "$tc/pi32v2/bin/clang" -target pi32v2 -Os -fno-builtin -ffunction-sections -fdata-sections -DSIZEOF_INT=4 -DFPM_64BIT -DNDEBUG \
       -Werror=implicit-function-declaration -I "$tmp/headers" -I "$root/firmware/hub/freestanding" -I "$src" \
       -c "$src/$f.c" -o "$tmp/target/$f.o"
    cc -std=c11 -O2 -fwrapv -fsanitize=address -DSIZEOF_INT=4 -DFPM_64BIT -DNDEBUG -I "$src" -c "$src/$f.c" -o "$tmp/host/$f.o"
done
"$tc/pi32v2/bin/clang" -target pi32v2 -Os -fno-builtin -ffunction-sections -fdata-sections -DSIZEOF_INT=4 -DFPM_64BIT -DMAD_PROBE_TARGET -DNDEBUG \
    -Werror=implicit-function-declaration -I "$tmp/headers" -I "$root/firmware/hub/freestanding" -I "$src" \
    -c "$here/mad_probe.c" -o "$tmp/target/probe.o"
# Relocatable section GC at the minimal decode and initializer entrypoints.
# Undefined references remain; this is explicitly not a standalone firmware.
"$tc/pi32v2/bin/ld" -r --gc-sections -e mad_probe_decode -u mad_probe_init "$tmp/target/"*.o -o "$tmp/reached.o"
"$tc/common/bin/objdump" -h "$tmp/reached.o" > "$tmp/sections"
"$tc/common/bin/objdump" -t "$tmp/reached.o" > "$tmp/symbols"
python3 - "$tmp" "$root/downloads/v1.2.9/memory.json" <<'PY'
import json,pathlib,re,sys
d=pathlib.Path(sys.argv[1])
base=json.loads(pathlib.Path(sys.argv[2]).read_text())
s=d.joinpath('sections').read_text()
text=sum(int(x,16) for x in re.findall(r'^\s*\d+\s+\.(?:text|rodata)(?:\.[^ ]+)?\s+([\da-f]+)\s',s,re.M))
pool=int(re.search(r'^\s*\d+\s+\.pool\s+([\da-f]+)\s',s,re.M).group(1),16)
for line in d.joinpath('symbols').read_text().splitlines():
    if '.pool' in line and 'probe_' in line: print(line)
r=base['regions'];flash=r['Application']['limit']-r['Application']['bytes'];ram=r['Pool']['limit']-r['Pool']['bytes']
print(f'libmad target relocatable code/rodata {text} B, decoder-only pool {pool} B')
print(f'Release flash arithmetic remainder {flash-text} B before integration; pool remainder {ram-pool} B before transport/TLS')
undefined=sorted({line.split()[-1] for line in d.joinpath('symbols').read_text().splitlines() if '*UND*' in line and len(line.split())>3})
print('Unresolved symbols:',', '.join(undefined))
assert pool>24004 and text>50000
PY
cc -std=c11 -O2 -fsanitize=address -DSIZEOF_INT=4 -DFPM_64BIT -I "$src" "$here/mad_probe.c" "$tmp/host/"*.o -Wl,--wrap=malloc,--wrap=calloc,--wrap=free -o "$tmp/mad"
cc -std=c11 -O2 "$here/probe.c" -o "$tmp/mini"
for spec in '32000 2 320k' '44100 2 128k' '48000 1 64k' '11025 1 24k'; do
    set -- $spec
    ffmpeg -nostdin -v error -f lavfi -i "aevalsrc=0.4*sin(2*PI*997*t)|0.3*sin(2*PI*2113*t):s=$1:d=2" -ac "$2" -c:a libmp3lame -b:a "$3" -write_xing 0 -id3v2_version 0 "$tmp/test.mp3" -y
    ASAN_OPTIONS=detect_leaks=0 "$tmp/mad" "$tmp/test.mp3" "$tmp/mad.pcm"
    "$tmp/mini" "$tmp/test.mp3" "$tmp/mini.pcm"
    python3 - "$tmp" <<'PY'
import pathlib,struct,sys,math
p=pathlib.Path(sys.argv[1])
a,b=[struct.unpack('<'+'h'*(len(d)//2),d) for d in ((p/'mad.pcm').read_bytes(),(p/'mini.pcm').read_bytes())]
assert len(a)==len(b)>0
e=[x-y for x,y in zip(a,b)]
peak=max(map(abs,e));rms=math.sqrt(sum(v*v for v in e)/len(e))
assert peak<=2 and rms<0.15,(peak,rms)
print(f'{len(a)} samples; fixed-point vs baseline max difference {peak} LSB, RMS {rms:.4f} LSB')
PY
done
