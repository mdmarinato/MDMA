#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Downloads pinned lwIP SOURCE only if no prepared tree is supplied.
# No external stream access; IPv4 traffic stays in memory.
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
root=$(CDPATH= cd -- "$here/../.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
if [ "$#" -eq 0 ]; then
    python3 "$root/firmware/hub/prepare.py" "$tmp"
    cd "$tmp"
else
    cd "$1"
fi
test "$(git -C lwip rev-parse HEAD)" = 77dcd25a72509eb83f72b033d219b1d40cd8eb95
set --
for unit in timeouts init def mem memp netif pbuf stats sys tcp tcp_in tcp_out inet_chksum ip ipv4/ip4 ipv4/ip4_addr; do
    set -- "$@" "lwip/src/core/$unit.c"
done
cc -std=gnu11 -O1 -fsanitize=undefined -fno-sanitize-recover -DMDMA_NATIVE_TCP_FIXTURE -Dmain=mdma_mixer_test_main -I"$root/firmware/src" -c "$root/firmware/tests/test-network-native.c" -o "$tmp/mixer.o"
cc -std=c11 -O1 -DMINIMP3_RADIO_SYNTH_CHUNK=6 -DMINIMP3_RADIO_FRAME_LIMIT=1441 -DMINIMP3_RADIO_EXACT_FRAME=1 -fsanitize=undefined -fno-sanitize-recover -Ihub -Ilwip/src/include -I "$root/firmware/src" "$here/test_tcp_client.c" "$@" "$tmp/mixer.o" -lm -o "$tmp/test"
"$tmp/test"

# Synthetic signal for end-to-end qualification, no network or music.
ffmpeg -nostdin -v error -f lavfi -i 'sine=frequency=997:sample_rate=48000:duration=4' -ac 1 -c:a libmp3lame -b:a 64k -write_xing 0 -id3v2_version 0 "$tmp/audio.mp3" -y
cc -std=c11 -O2 "$here/probe.c" -o "$tmp/probe"
"$tmp/probe" "$tmp/audio.mp3" "$tmp/raw.pcm"
python3 - "$tmp/raw.pcm" "$tmp/ref.pcm" <<'PYREF'
import pathlib,struct,sys
data=pathlib.Path(sys.argv[1]).read_bytes()
pcm=struct.unpack('<'+'h'*(len(data)//2),data)
out=[]
for i in range((len(pcm)*44100+47999)//48000):
    at,frac=divmod(i*48000,44100)
    a,b=pcm[at],pcm[min(at+1,len(pcm)-1)]
    num=(b-a)*frac
    v=a+(-1 if num<0 else 1)*((abs(num)+22050)//44100)
    out.extend([v,v])
pathlib.Path(sys.argv[2]).write_bytes(struct.pack('<'+'h'*len(out),*out))
PYREF
"$tmp/test" "$tmp/audio.mp3" "$tmp/ref.pcm"
