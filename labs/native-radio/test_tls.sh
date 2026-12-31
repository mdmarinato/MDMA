#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Host-only authenticated synthetic TLS fixture plus real pi32v2 compile probe.
# Usage: test_tls.sh TOOLCHAIN [PINNED_BEARSSL]
set -eu
test "$#" -ge 1 && test "$#" -le 2
tc=$(CDPATH= cd -- "$1" && pwd)
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
root=$(CDPATH= cd -- "$here/../.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
rev=8ef7680081c61b486622f2d983c0d3d21e83caad
if [ "$#" -eq 2 ]; then src=$(CDPATH= cd -- "$2" && pwd); else
    src="$tmp/BearSSL";git init -q "$src"
    git -C "$src" fetch -q --depth=1 https://www.bearssl.org/git/BearSSL refs/tags/v0.6
    git -C "$src" checkout -q --detach FETCH_HEAD
fi
test "$(git -C "$src" rev-parse HEAD)" = "$rev"
test -z "$(git -C "$src" status --porcelain)"
make -C "$src" -j4 >"$tmp/host-build.log" 2>&1 || { tail -30 "$tmp/host-build.log"; exit 1; }
cd "$tmp"
# Ephemeral local certificates; never commit private keys or generated anchors.
openssl req -x509 -newkey ec -pkeyopt ec_paramgen_curve:P-256 -nodes -keyout root.key -out root.pem -days 2 -subj '/CN=MDMA lab CA' -addext 'basicConstraints=critical,CA:TRUE' -addext 'keyUsage=critical,keyCertSign,cRLSign' >/dev/null 2>&1
openssl req -new -newkey ec -pkeyopt ec_paramgen_curve:P-256 -nodes -keyout leaf.key -out leaf.csr -subj '/CN=radio.fixture' >/dev/null 2>&1
printf 'basicConstraints=critical,CA:FALSE\nkeyUsage=critical,digitalSignature\nextendedKeyUsage=serverAuth\nsubjectAltName=DNS:radio.fixture\n' >leaf.ext
openssl x509 -req -in leaf.csr -CA root.pem -CAkey root.key -CAcreateserial -out leaf.pem -days 1 -extfile leaf.ext >/dev/null 2>&1
openssl req -x509 -newkey ec -pkeyopt ec_paramgen_curve:P-256 -nodes -keyout other.key -out other.pem -days 2 -subj '/CN=Untrusted CA' -addext 'basicConstraints=critical,CA:TRUE' -addext 'keyUsage=critical,keyCertSign,cRLSign' >/dev/null 2>&1
openssl x509 -req -sha384 -in leaf.csr -CA root.pem -CAkey root.key -CAserial root.srl -out sha384.pem -days 1 -extfile leaf.ext >/dev/null 2>&1
openssl x509 -req -in leaf.csr -CA other.pem -CAkey other.key -CAcreateserial -out untrusted.pem -days 1 -extfile leaf.ext >/dev/null 2>&1
openssl req -x509 -newkey rsa:2048 -nodes -keyout rsa-root.key -out rsa-root.pem -days 2 -subj '/CN=MDMA lab RSA CA' -addext 'basicConstraints=critical,CA:TRUE' -addext 'keyUsage=critical,keyCertSign,cRLSign' >/dev/null 2>&1
openssl req -new -newkey rsa:2048 -nodes -keyout rsa-leaf.key -out rsa-leaf.csr -subj '/CN=radio.fixture' >/dev/null 2>&1
openssl x509 -req -in rsa-leaf.csr -CA rsa-root.pem -CAkey rsa-root.key -CAcreateserial -out rsa-leaf.pem -days 1 -extfile leaf.ext >/dev/null 2>&1
for profile in broad p256; do
    if [ "$profile" = p256 ]; then
        flag=-DMDMA_TLS_P256_ONLY
        "$src/build/brssl" ta -q root.pem >anchors.h
    else
        flag=
        "$src/build/brssl" ta -q root.pem rsa-root.pem >anchors.h
    fi
    cc -std=c11 -O2 -Wall -Wextra -Werror $flag -I "$src/inc" -I "$tmp" "$here/test_tls_client.c" "$src/build/libbearssl.a" -o client
    echo "Host profile: $profile"
    python3 "$here/test_tls_fixture.py" "$tmp" "$profile"
done
# All BearSSL sources compile for target, OS clock/entropy disabled.
# Reachable code is reduced with relocatable section GC; not a final link.
mkdir "$tmp/target"
export src out="$tmp/target" TC="$tc/pi32v2/bin/clang" mdma="$root"
cd "$src"
find src -name '*.c' -print0 | xargs -0 -P4 -I{} sh -c '
f=$1; dest=$out/$(echo "$f" | tr / _).o
"$TC" -target pi32v2 -Os -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -DBR_USE_UNIX_TIME=0 -DBR_USE_URANDOM=0 -DBR_USE_WIN32_TIME=0 -DBR_USE_WIN32_RAND=0 -DBR_RDRAND=0 -DBR_64=0 -Werror=implicit-function-declaration -I "$mdma/firmware/hub/freestanding" -I "$src/inc" -I "$src/src" -c "$f" -o "$dest"
' sh {}
for profile in broad-full broad-small p256-small; do
    case "$profile" in
       broad-full) flags=-DMDMA_TLS_BUFFER_SIZE=BR_SSL_BUFSIZE_MONO;;
       broad-small) flags=-DMDMA_TLS_BUFFER_SIZE=RADIO_TLS_SMALL;;
       p256-small) flags="-DMDMA_TLS_BUFFER_SIZE=RADIO_TLS_SMALL -DMDMA_TLS_P256_ONLY";;
    esac
    "$TC" -target pi32v2 -Os -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -Werror=implicit-function-declaration $flags \
       -I "$root/firmware/hub/freestanding" -I "$src/inc" -c "$here/tls_target_probe.c" -o "$tmp/probe.o"
    "$tc/pi32v2/bin/ld" -r --gc-sections -e tls_start -u tls_state -u tls_receive_record -u tls_receive_record_ack \
       -u tls_send_record -u tls_send_record_ack -u tls_receive_app -u tls_receive_app_ack -u tls_send_app \
       -u tls_send_app_ack -u tls_flush "$tmp/probe.o" "$tmp/target/"*.o -o "$tmp/reached.o"
    "$tc/common/bin/objdump" -h "$tmp/reached.o" > "$tmp/sections"
    "$tc/common/bin/objdump" -t "$tmp/reached.o" > "$tmp/symbols"
    python3 - "$tmp" "$profile" <<'PY'
import pathlib,re,sys
d=pathlib.Path(sys.argv[1]);s=d.joinpath('sections').read_text()
text=sum(int(x,16) for x in re.findall(r'^\s*\d+\s+\.(?:text|rodata)(?:\.[^ ]+)?\s+([\da-f]+)\s',s,re.M))
pool=int(re.search(r'^\s*\d+\s+\.pool\s+([\da-f]+)\s',s,re.M).group(1),16)
print(sys.argv[2], 'TLS-only relocatable code/rodata',text,'pool',pool,
      'pool remaining after 24004 B radio',45628-24004-pool)
for line in d.joinpath('symbols').read_text().splitlines():
    if 'tls_buffer' in line or 'tls_client' in line or 'tls_x509' in line or '*UND*' in line:print(line)
PY
done
