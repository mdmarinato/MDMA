#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
# Deterministic non-musical test waveforms: burst noise, impulses, silence,
# and different left/right tone frequencies to exercise joint stereo.
python3 - "$tmp" <<'PY'
import pathlib,random,math,sys,wave,struct
root=pathlib.Path(sys.argv[1]);rng=random.Random(1729)
for rate in (32000,44100,48000,24000,22050,11025,8000):
    with wave.open(str(root/f'{rate}.wav'),'wb') as f:
        f.setparams((2,2,rate,0,'NONE','none'))
        raw=bytearray()
        for j in range(rate*2):
            t=j/rate;part=(j*20//rate)%10
            if part==0: l=r=0
            elif part in (1,2): l=rng.randint(-28000,28000);r=rng.randint(-20000,20000)
            elif part==3: l=30000 if j%131==0 else 0;r=-28000 if j%211==0 else 0
            else:
                l=int(19000*math.sin(2*math.pi*997*t));r=int(15000*math.sin(2*math.pi*2113*t))
            raw.extend(struct.pack('<hh',l,r))
        f.writeframes(raw)
PY
for spec in '32000 2 320k' '44100 2 128k' '48000 2 192k' '24000 2 64k' '22050 1 48k' '11025 1 24k' '8000 1 16k'; do
    set -- $spec
    ffmpeg -nostdin -v error -i "$tmp/$1.wav" -ac "$2" -c:a libmp3lame -b:a "$3" -write_xing 0 -id3v2_version 0 "$tmp/$1.mp3"
done
ffmpeg -nostdin -v error -i "$tmp/44100.wav" -ac 2 -c:a libmp3lame -q:a 3 -write_xing 0 -id3v2_version 0 "$tmp/vbr.mp3"
# Exercise qualified 6-band and smallest 2-band windows, with
# sanitizer and state equality against untouched upstream.
flags="-std=c11 -O2 -Wall -Wextra -Werror -fsanitize=undefined,address -fno-sanitize-recover"
cc $flags -Dmp3dec_init=baseline_init -Dmp3dec_decode_frame=baseline_decode -c scratch_decoder.c -o "$tmp/base.o"
# Optional explicit research probe (4-band failed persistent-state test).
chunks="6 2"
if [ "${MDMA_SYNTH_PROBE:-}" = 4 ]; then chunks=4; fi
for chunk in $chunks; do
    cc $flags -DMINIMP3_RADIO_SYNTH_CHUNK="$chunk" -DMINIMP3_RADIO_FRAME_LIMIT=1441 -DMINIMP3_RADIO_EXACT_FRAME=1 -Dmp3dec_init=bounded_init -Dmp3dec_decode_frame=bounded_decode -c scratch_decoder.c -o "$tmp/bounded.o"
    cc $flags test_scratch.c "$tmp/base.o" "$tmp/bounded.o" -o "$tmp/test"
    ASAN_OPTIONS=detect_leaks=0 "$tmp/test" "$tmp"/*.mp3
done
