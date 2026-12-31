#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Real pinned lwIP + BearSSL encrypted in-memory fixture. No radio/audio
# hardware, public Internet, saved keys, protected music or flash.
# Usage: test_tls_tcp.sh PREPARED_LWIP PINNED_BEARSSL [PINNED_ROUTER]
set -eu
test "$#" -ge 2 && test "$#" -le 3
router=
if [ "$#" = 3 ]; then router=$(CDPATH= cd -- "$3" && pwd); fi
lwip=$(CDPATH= cd -- "$1" && pwd)
bear=$(CDPATH= cd -- "$2" && pwd)
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
root=$(CDPATH= cd -- "$here/../.." && pwd)
test "$(git -C "$lwip/lwip" rev-parse HEAD)" = 77dcd25a72509eb83f72b033d219b1d40cd8eb95
test "$(git -C "$bear" rev-parse HEAD)" = 8ef7680081c61b486622f2d983c0d3d21e83caad
test -z "$(git -C "$bear" status --porcelain)"
cmp "$root/firmware/hub/lwipopts.h" "$lwip/hub/lwipopts.h"
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
make -C "$bear" -j4 >"$tmp/host-build.log" 2>&1 || { tail -30 "$tmp/host-build.log"; exit 1; }
cd "$tmp"
synth_chunk=${MDMA_NATIVE_SYNTH_CHUNK:-6}
case "$synth_chunk" in 2|6) ;; *) exit 2;; esac
recordflags=-DMDMA_NATIVE_NO_REDIRECT_LOCATION=1
fixture_host=radio.fixture
if [ "${MDMA_NATIVE_ISOLATED_BENCH:-0}" = 1 ]; then
    recordflags="$recordflags -DMDMA_NATIVE_ISOLATED_BENCH=1"
    fixture_host=radio.fixture.test
fi
hubflags=
if [ "${MDMA_NATIVE_ONLY_LAB:-0}" = 1 ]; then
    hubflags=-DMDMA_NATIVE_ONLY_LAB=1
    recordflags="$recordflags $hubflags"
fi
aaflag=
if [ "${MDMA_NATIVE_AA_LAB:-0}" = 1 ]; then
    recordflags="$recordflags -DMDMA_NATIVE_AA_LAB=1"
    aaflag=--aa
fi
if [ "${MDMA_TLS_ICY_FIXTURE:-0}" = 1 ]; then recordflags="$recordflags -DMDMA_TEST_TLS_ICY=1"; fi
if [ "${MDMA_NATIVE_FULL_RECORD_LAB:-0}" = 1 ]; then recordflags="$recordflags -DMDMA_NATIVE_FULL_RECORD_LAB=1"; fi
if [ "${MDMA_NATIVE_CHAIN_RX_LAB:-0}" = 1 ]; then
    test "${MDMA_NATIVE_ONLY_LAB:-0}" = 1
    recordflags="$recordflags -DMDMA_NATIVE_CHAIN_RX_LAB=1"
fi
if [ "${MDMA_NATIVE_EARLY_ARP_LAB:-0}" = 1 ]; then
    test "${MDMA_NATIVE_ONLY_LAB:-0}" = 1
    recordflags="$recordflags -DMDMA_NATIVE_EARLY_ARP_LAB=1"
fi
if [ "${MDMA_TEST_RENEW_FAILURE_FIXTURE:-0}" = 1 ]; then
    test "${MDMA_TEST_RENEW_FIXTURE:-0}" = 1
    test "${MDMA_NATIVE_EARLY_ARP_LAB:-0}" = 1
    test "${MDMA_NATIVE_CHAIN_RX_LAB:-0}" = 1
    recordflags="$recordflags -DMDMA_TEST_RENEW_FAILURE_FIXTURE=1"
fi
if [ "${MDMA_TEST_RENEW_FIXTURE:-0}" = 1 ]; then
    test "${MDMA_TEST_PACED_FIXTURE:-0}" = 1
    recordflags="$recordflags -DMDMA_TEST_RENEW_FIXTURE=1"
fi
if [ "${MDMA_TEST_PACED_FIXTURE:-0}" = 1 ]; then
    # This regression model is specifically calibrated to the broad, full
    # record, 320kbps stereo synthetic ICY path. Other experiments differ.
    test -n "$router"
    test "${MDMA_NATIVE_ONLY_LAB:-0}" = 1
    test "${MDMA_NATIVE_ISOLATED_BENCH:-0}" = 1
    test "${MDMA_NATIVE_FULL_RECORD_LAB:-0}" = 1
    test "${MDMA_TLS_FIXTURE:-p256}" = rsa
    test "${MDMA_TLS_AUDIO_FIXTURE:-mono64}" = stereo320
    test "${MDMA_TLS_ICY_FIXTURE:-0}" = 1
    recordflags="$recordflags -DMDMA_TEST_PACED_FIXTURE=1"
fi
if [ -n "${MDMA_NATIVE_INGEST_CAP:-}" ]; then
    test "${MDMA_NATIVE_ONLY_LAB:-0}" = 1
    test "${MDMA_NATIVE_FULL_RECORD_LAB:-0}" = 1
    case "$MDMA_NATIVE_INGEST_CAP" in 4096|8192|16384) ;; *) exit 2;; esac
    recordflags="$recordflags -DMDMA_NATIVE_INGEST_CAP=$MDMA_NATIVE_INGEST_CAP"
fi
pcmflags=
if [ -n "${MDMA_NATIVE_PCM_FRAMES:-}" ]; then
    test "${MDMA_NATIVE_ONLY_LAB:-0}" = 1
    test "${MDMA_NATIVE_FULL_RECORD_LAB:-0}" = 1
    case "$MDMA_NATIVE_PCM_FRAMES" in 12288|14336|16384) ;; *) exit 2;; esac
    if [ "$MDMA_NATIVE_PCM_FRAMES" = 16384 ] && [ "${MDMA_NATIVE_INGEST_CAP:-4096}" = 16384 ]; then
        echo "Largest combined rings exceed lab pool budget" >&2; exit 2
    fi
    pcmflags="-DMDMA_NATIVE_ONLY_LAB=1 -DMDMA_NATIVE_FULL_RECORD_LAB=1 -DMDMA_NATIVE_PCM_FRAMES=$MDMA_NATIVE_PCM_FRAMES"
fi
case "${MDMA_TLS_FIXTURE:-p256}" in
    p256) keyflags="-newkey ec -pkeyopt ec_paramgen_curve:P-256"; tlsflags=-DMDMA_TLS_P256_ONLY; keytag=EC_X;;
    rsa) keyflags="-newkey rsa:2048"; tlsflags=-DMDMA_TEST_TLS_RSA; keytag=RSA_P;;
    *) echo 'Unsupported fixture profile' >&2; exit 2;;
esac
openssl req -x509 $keyflags -nodes -keyout root.key -out root.pem -days 2 -subj '/CN=MDMA lab CA' -addext 'basicConstraints=critical,CA:TRUE' -addext 'keyUsage=critical,keyCertSign,cRLSign' >/dev/null 2>&1
openssl req -new $keyflags -nodes -keyout leaf.key -out leaf.csr -subj "/CN=$fixture_host" >/dev/null 2>&1
printf 'basicConstraints=critical,CA:FALSE\nkeyUsage=critical,digitalSignature\nextendedKeyUsage=serverAuth\nsubjectAltName=DNS:%s\n' "$fixture_host" >leaf.ext
openssl x509 -req -in leaf.csr -CA root.pem -CAkey root.key -CAcreateserial -out leaf.pem -days 1 -extfile leaf.ext >/dev/null 2>&1
"$bear/build/brssl" ta -q root.pem >anchors.h
"$bear/build/brssl" chain -q leaf.pem >chain.h
"$bear/build/brssl" skey -q -C leaf.key | sed -n "/^static const unsigned char ${keytag}/,\$p" >server_key.h
test -s server_key.h
case "${MDMA_TLS_AUDIO_FIXTURE:-mono64}" in
    mono64)
        rate=48000;channels=1
        ffmpeg -nostdin -v error -f lavfi -i 'sine=frequency=997:sample_rate=48000:duration=4' -ac 1 -c:a libmp3lame -b:a 64k -write_xing 0 -id3v2_version 0 audio.mp3;;
    stereo48)
        rate=48000;channels=2
        ffmpeg -nostdin -v error -f lavfi -i 'aevalsrc=0.12*sin(2*PI*997*t)|0.10*sin(2*PI*2113*t):s=48000:d=4' -ac 2 -c:a libmp3lame -b:a 320k -write_xing 0 -id3v2_version 0 audio.mp3;;
    stereo320)
        rate=32000;channels=2
        ffmpeg -nostdin -v error -f lavfi -i 'aevalsrc=0.12*sin(2*PI*997*t)|0.10*sin(2*PI*2113*t):s=32000:d=4' -ac 2 -c:a libmp3lame -b:a 320k -write_xing 0 -id3v2_version 0 audio.mp3
        python3 - <<'PYFRAME'
import pathlib
d=pathlib.Path("audio.mp3").read_bytes()
assert len(d)%1440==0 and len(d)>150000
for i in range(0,len(d),1440):
    h=d[i:i+4]
    assert h[0]==255 and h[1]&0xfe==0xfa and h[2]>>4==14 and (h[2]>>2)&3==2 and not h[2]&2 and h[3]>>6!=3
print(f"{len(d)//1440} actual 1440-byte MP3 stereo frames at 320 kbps / 32 kHz")
PYFRAME
        ;;
    *) echo 'Unsupported audio fixture' >&2; exit 2;;
esac
cc -std=c11 -O2 "$here/probe.c" -o probe
./probe audio.mp3 raw.pcm
python3 "$here/fixture_resample.py" raw.pcm ref.pcm "$rate" "$channels" $aaflag
cc -std=gnu11 -O1 -fsanitize=undefined -fno-sanitize-recover -DMDMA_NATIVE_TCP_FIXTURE $pcmflags -Dmain=mdma_mixer_test_main \
    -I "$root/firmware/src" -c "$root/firmware/tests/test-network-native.c" -o mixer.o
cd "$lwip";set --
for unit in timeouts init def mem memp netif pbuf stats sys tcp tcp_in tcp_out inet_chksum ip ipv4/ip4 ipv4/ip4_addr; do
    set -- "$@" "lwip/src/core/$unit.c"
done
cc -std=c11 -O1 -DMINIMP3_RADIO_SYNTH_CHUNK="$synth_chunk" -DMINIMP3_RADIO_FRAME_LIMIT=1441 -DMINIMP3_RADIO_EXACT_FRAME=1 $tlsflags $recordflags \
    -fsanitize=undefined -fno-sanitize-recover -Ihub -Ilwip/src/include -I"$bear/inc" -I"$tmp" -I"$root/firmware/src" "$here/test_tls_tcp.c" "$@" \
    "$tmp/mixer.o" "$bear/build/libbearssl.a" -lm -o "$tmp/test"
now=$(date +%s)
"$tmp/test" "$tmp/audio.mp3" "$tmp/ref.pcm" $((719528+now/86400)) $((now%86400))
# Same encrypted fixture now uses shared production Hub netif/queue,
# gated exclusive native owner. Only test peer ingress bypasses admission.
cc -std=gnu11 -O1 -fsanitize=undefined -fno-sanitize-recover -DMDMA_NATIVE_TCP_FIXTURE -DMDMA_NATIVE_HUB_FIXTURE $pcmflags \
    -Dmain=mdma_mixer_test_main -I "$root/firmware/src" -c "$root/firmware/tests/test-network-native.c" -o "$tmp/hub-mixer.o"
cc -std=c11 -O1 -DMINIMP3_RADIO_SYNTH_CHUNK="$synth_chunk" -DMINIMP3_RADIO_FRAME_LIMIT=1441 -DMINIMP3_RADIO_EXACT_FRAME=1 $tlsflags $recordflags \
    -DMDMA_NETWORK=1 -DMDMA_NATIVE_TCP_LAB=1 -DMDMA_TEST_HUB_NATIVE=1 -fsanitize=undefined -fno-sanitize-recover \
    -Ihub -Ilwip/src/include -I"$bear/inc" -I"$tmp" -I"$root/firmware/src" "$here/test_tls_tcp.c" "$root/firmware/hub/hub.c" "$@" \
    "$tmp/hub-mixer.o" "$bear/build/libbearssl.a" -lm -o "$tmp/test-hub"
"$tmp/test-hub" "$tmp/audio.mp3" "$tmp/ref.pcm" $((719528+now/86400)) $((now%86400))

if [ -n "$router" ]; then
    cd "$tmp"
    # A valid finite stream smaller than the 4096-frame native prebuffer.
    ffmpeg -nostdin -v error -f lavfi -i 'sine=frequency=997:sample_rate=48000:duration=0.025' -ac 1 -c:a libmp3lame -b:a 64k -write_xing 0 -id3v2_version 0 short.mp3
    ./probe short.mp3 short.raw
    python3 "$here/fixture_resample.py" short.raw short.pcm 48000 1 $aaflag
    test "$(wc -c < short.pcm)" -lt 16384
    cd "$lwip"
    test "$(git -C "$router" rev-parse HEAD)" = db71f370aa3b327e298b818855ba952dd3b9948f
    test -z "$(git -C "$router" status --porcelain)"
    # Test-only wrapper redirects only fake server-side frames, while
    # client uses actual production Hub output, Wi-Fi frame construction,
    # route/address/neighbor lifecycle and bounded queues.
    cc -std=c11 -O1 -DMDMA_NETWORK=1 -DMDMA_NATIVE_TCP_LAB=1 $hubflags -Dhub_native_open=hub_native_open_impl -Dhub_native_input=hub_native_input_impl \
        -fsanitize=undefined -fno-sanitize-recover -Ihub -Ilwip/src/include -I"$root/firmware/src" \
        -c "$root/firmware/hub/hub.c" -o "$tmp/hub-session.o"
    cc -std=c11 -O1 -DMINIMP3_RADIO_SYNTH_CHUNK="$synth_chunk" -DMINIMP3_RADIO_FRAME_LIMIT=1441 -DMINIMP3_RADIO_EXACT_FRAME=1 \
        $tlsflags $recordflags -DMDMA_NETWORK=1 -DMDMA_NATIVE_TCP_LAB=1 -fsanitize=undefined -fno-sanitize-recover \
        -Ihub -Ilwip/src/include -I"$bear/inc" -I"$tmp" -I"$router/src/wifi" -I"$root/firmware/src" \
        "$here/test_station_session.c" "$tmp/hub-session.o" "$@" "$tmp/hub-mixer.o" "$bear/build/libbearssl.a" -lm -o "$tmp/test-station"
    "$tmp/test-station" "$tmp/audio.mp3" "$tmp/ref.pcm" $((719528+now/86400)) $((now%86400)) "$tmp/short.mp3" "$tmp/short.pcm"
fi
