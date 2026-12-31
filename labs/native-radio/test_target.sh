#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Usage: test_target.sh <toolchain directory> <prepared lwIP tree> <pinned router>
# Compile-only measurement with existing freestanding SDK headers. No device
# link or execution. Caller must supply the project's hash-verified toolchain.
set -eu
test "$#" = 3
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
root=$(CDPATH= cd -- "$here/../.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
test "$(git -C "$2/lwip" rev-parse HEAD)" = 77dcd25a72509eb83f72b033d219b1d40cd8eb95
test "$(git -C "$3" rev-parse HEAD)" = db71f370aa3b327e298b818855ba952dd3b9948f
test -z "$(git -C "$3" status --porcelain)"
cmp "$root/firmware/hub/lwipopts.h" "$2/hub/lwipopts.h"
chunk=${MDMA_SYNTH_CHUNK:-18}
case "$chunk" in 2|4|6|8|10|12|14|16|18) ;; *) echo 'Invalid synthesis chunk' >&2; exit 2;; esac
# The 18-band comparison is the untouched upstream branch, not the tiled path.
if [ "$chunk" = 18 ]; then synthflag=; else synthflag="-DMINIMP3_RADIO_SYNTH_CHUNK=$chunk"; fi
limit=${MDMA_FRAME_LIMIT:-0}
case "$limit" in 0) limitflag=;; 1441) limitflag=-DMINIMP3_RADIO_FRAME_LIMIT=1441;; *) exit 2;; esac
exact=${MDMA_EXACT_FRAME:-0}
case "$exact" in 0) exactflag=;; 1) test "$limit" = 1441; exactflag=-DMINIMP3_RADIO_EXACT_FRAME=1;; *) exit 2;; esac
echo "Decoder synthesis chunk: $chunk bands; frame limit: $limit (0=upstream); exact frame: $exact"
"$1/pi32v2/bin/clang" $synthflag $limitflag $exactflag -target pi32v2 -Os -ffreestanding -fno-builtin -ffunction-sections -Werror=implicit-function-declaration \
    -I "$root/firmware/hub/freestanding" -I "$root/firmware/src" -I "$2/hub" -I "$2/lwip/src/include" -I "$3/src/wifi" \
    "$here/target_probe.c" -c -o "$tmp/target.o"
"$1/common/bin/objdump" -t "$tmp/target.o" > "$tmp/symbols"
"$1/common/bin/objdump" -h "$tmp/target.o" > "$tmp/sections"
"$1/common/bin/objdump" -d "$tmp/target.o" > "$tmp/disassembly"
"$1/pi32v2/bin/ld" -r --gc-sections -e probe_step -u probe_begin -u probe_start -u probe_query -u probe_dns \
    -u probe_link -u probe_bind -u probe_arp -u probe_dns_send -u probe_dns_rx -u probe_tcp_send -u probe_tcp_rx \
    "$tmp/target.o" -o "$tmp/reached.o"
"$1/common/bin/objdump" -h "$tmp/reached.o" > "$tmp/reached_sections"
python3 - "$tmp" "$root/downloads/v1.2.9/memory.json" <<'PY'
import json,pathlib,re,sys
d=pathlib.Path(sys.argv[1])
baseline=json.loads(pathlib.Path(sys.argv[2]).read_text())
symbols=d.joinpath('symbols').read_text().splitlines()
sizes={}
for line in symbols:
    m=re.match(r'^\w+\s+g\s+O?\s*\.pool\s+(\w+)\s+(radio_\w+)$',line)
    if m:
        sizes[m.group(2)]=int(m.group(1),16)
assert set(sizes)=={'radio_ingest','radio_pipeline','radio_tcp','radio_dns','radio_link'},sizes
used=sum(sizes.values())
pool=baseline['regions']['Pool']
free=pool['limit']-pool['bytes']
for name,size in sorted(sizes.items()):print(f'{name}: {size} B')
print(f'New pool objects: {used} B; release pool free: {free} B; arithmetic remainder: {free-used} B before TLS, extra buffers and stack')
assert used<free
sections=d.joinpath('sections').read_text()
actual=int(re.search(r'^\s*\d+\s+\.pool\s+([\da-f]+)\s',sections,re.M).group(1),16)
assert actual==used,(actual,used)
print(f"Release stack reservations: ustack {baseline['stack_reserved']['ustack']} B, sstack {baseline['stack_reserved']['sstack']} B. Neither is runtime peak.")
code=sum(int(s,16) for s in re.findall(r'^\s*\d+\s+\.(?:text|rodata)(?:\.[^ ]+)?\s+([\da-f]+)\s',sections,re.M))
print(f'Unlinked object text/rodata incl. pinned driver: {code} B, not incremental flash or linked size')
reached=sum(int(x,16) for x in re.findall(r'^\s*\d+\s+\.(?:text|rodata)(?:\.[^ ]+)?\s+([\da-f]+)\s',d.joinpath('reached_sections').read_text(),re.M))
print(f'Relocatable reached text/rodata across radio entrypoints: {reached} B; existing driver overlap and unresolved symbols remain')
undefined=[line.split()[-1] for line in symbols if '*UND*' in line and len(line.split())>3]
print('Undefined symbols (link gates):',', '.join(undefined))
dis=d.joinpath('disassembly').read_text()
match=re.search(r'^mp3dec_decode_frame:\n((?:[^\n]*\n){6})',dis,re.M)
assert match
print('Decoder prologue (inspect actual target stack adjustment; NOT a peak stack measurement):')
print(match.group(1).rstrip())
PY
