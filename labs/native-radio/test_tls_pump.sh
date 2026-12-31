#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Host-only authenticated record pump versus independently implemented
# TLS peer that ignores maximum-fragment-length. Prepared source dirs:
# BearSSL v0.6, tlslite-ng 7e95ea1..., Python ecdsa 0.19.1/six 1.17.0.
# No music, public servers, persistent certificates or target hardware.
set -eu
test "$#" -eq 3
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
bear=$(CDPATH= cd -- "$1" && pwd)
peer=$(CDPATH= cd -- "$2" && pwd)
deps=$(CDPATH= cd -- "$3" && pwd)
test "$(git -C "$bear" rev-parse HEAD)" = 8ef7680081c61b486622f2d983c0d3d21e83caad
test "$(git -C "$peer" rev-parse HEAD)" = 7e95ea1a86c0d42d8d931ff14134d31f01ce1d76
test -z "$(git -C "$bear" status --porcelain)"
test -z "$(git -C "$peer" status --porcelain)"
export PYTHONPATH="$peer:$deps"
python3 - <<'PY'
import ecdsa,six
assert ecdsa.__version__=="0.19.1" and six.__version__=="1.17.0"
PY
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
make -C "$bear" -j4 >"$tmp/host-build.log" 2>&1 || { tail -30 "$tmp/host-build.log"; exit 1; }
cd "$tmp"
recordflags=
if [ "${MDMA_NATIVE_FULL_RECORD_LAB:-0}" = 1 ]; then recordflags=-DMDMA_NATIVE_FULL_RECORD_LAB=1; fi
openssl req -x509 -newkey ec -pkeyopt ec_paramgen_curve:P-256 -nodes -keyout root.key -out root.pem -days 2 -subj '/CN=MDMA lab CA' -addext 'basicConstraints=critical,CA:TRUE' -addext 'keyUsage=critical,keyCertSign,cRLSign' >/dev/null 2>&1
openssl req -new -newkey ec -pkeyopt ec_paramgen_curve:P-256 -nodes -keyout leaf.key -out leaf.csr -subj '/CN=radio.fixture' >/dev/null 2>&1
printf 'basicConstraints=critical,CA:FALSE\nkeyUsage=critical,digitalSignature\nextendedKeyUsage=serverAuth\nsubjectAltName=DNS:radio.fixture\n' >leaf.ext
openssl x509 -req -in leaf.csr -CA root.pem -CAkey root.key -CAcreateserial -out leaf.pem -days 1 -extfile leaf.ext >/dev/null 2>&1
"$bear/build/brssl" ta -q root.pem >anchors.h
cc -std=c11 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover -DMDMA_TLS_P256_ONLY $recordflags \
    -I "$bear/inc" -I "$tmp" "$here/test_tls_pump.c" "$bear/build/libbearssl.a" -o pump
ASAN_OPTIONS=detect_leaks=0 python3 "$here/test_tls_ignoring_mfl.py" "$tmp"

# Exercise the real decoder/resampler and physical ring host harness using
# authenticated MP3 from the independent TLS peer, including a real late
# over-limit record while the sample capture owner is armed.
ffmpeg -nostdin -v error -f lavfi -i 'sine=frequency=997:sample_rate=48000:duration=4' -ac 1 -c:a libmp3lame -b:a 64k -write_xing 0 -id3v2_version 0 audio.mp3
cc -std=c11 -O2 "$here/probe.c" -o probe
./probe audio.mp3 raw.pcm
python3 - <<'PY'
import pathlib,struct
d=pathlib.Path("raw.pcm").read_bytes()
pcm=struct.unpack("<"+"h"*(len(d)//2),d);out=[]
for i in range((len(pcm)*44100+47999)//48000):
    at,frac=divmod(i*48000,44100);a,b=pcm[at],pcm[min(at+1,len(pcm)-1)]
    num=(b-a)*frac;v=a+(-1 if num<0 else 1)*((abs(num)+22050)//44100)
    out.extend([v,v])
pathlib.Path("ref.pcm").write_bytes(struct.pack("<"+"h"*len(out),*out))
PY
root=$(CDPATH= cd -- "$here/../.." && pwd)
cc -std=gnu11 -O1 -fsanitize=undefined -fno-sanitize-recover -DMDMA_NATIVE_TCP_FIXTURE -Dmain=mdma_mixer_test_main \
    -I "$root/firmware/src" -c "$root/firmware/tests/test-network-native.c" -o mixer.o
cc -std=c11 -O1 -fsanitize=undefined -fno-sanitize-recover -DMINIMP3_RADIO_SYNTH_CHUNK=6 -DMINIMP3_RADIO_FRAME_LIMIT=1441 -DMINIMP3_RADIO_EXACT_FRAME=1 \
    -DMDMA_TLS_P256_ONLY $recordflags -I "$bear/inc" -I "$tmp" -I "$root/firmware/src" "$here/test_tls_audio.c" mixer.o "$bear/build/libbearssl.a" -lm -o audio
python3 "$here/test_tls_audio.py" "$tmp"
