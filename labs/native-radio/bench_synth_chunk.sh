#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
ffmpeg -nostdin -v error -f lavfi -i 'aevalsrc=0.12*sin(2*PI*997*t)|0.10*sin(2*PI*2113*t):s=32000:d=4' -ac 2 -c:a libmp3lame -b:a 320k -write_xing 0 -id3v2_version 0 "$tmp/fixture.mp3"
for k in 2 6; do
    cc -std=c11 -O2 -DMINIMP3_RADIO_SYNTH_CHUNK="$k" -DMINIMP3_RADIO_FRAME_LIMIT=1441 -DMINIMP3_RADIO_EXACT_FRAME=1 -Dmp3dec_init=init"$k" -Dmp3dec_decode_frame=decode"$k" -c "$here/scratch_decoder.c" -o "$tmp/$k.o"
done
cc -std=c11 -O2 -Wall -Wextra -Werror "$here/bench_synth_chunk.c" "$tmp/2.o" "$tmp/6.o" -o "$tmp/bench"
"$tmp/bench" "$tmp/fixture.mp3"
