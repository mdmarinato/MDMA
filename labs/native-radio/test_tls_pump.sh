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
openssl req -x509 -newkey ec -pkeyopt ec_paramgen_curve:P-256 -nodes -keyout root.key -out root.pem -days 2 -subj '/CN=MDMA lab CA' -addext 'basicConstraints=critical,CA:TRUE' -addext 'keyUsage=critical,keyCertSign,cRLSign' >/dev/null 2>&1
openssl req -new -newkey ec -pkeyopt ec_paramgen_curve:P-256 -nodes -keyout leaf.key -out leaf.csr -subj '/CN=radio.fixture' >/dev/null 2>&1
printf 'basicConstraints=critical,CA:FALSE\nkeyUsage=critical,digitalSignature\nextendedKeyUsage=serverAuth\nsubjectAltName=DNS:radio.fixture\n' >leaf.ext
openssl x509 -req -in leaf.csr -CA root.pem -CAkey root.key -CAcreateserial -out leaf.pem -days 1 -extfile leaf.ext >/dev/null 2>&1
"$bear/build/brssl" ta -q root.pem >anchors.h
cc -std=c11 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover -DMDMA_TLS_P256_ONLY \
    -I "$bear/inc" -I "$tmp" "$here/test_tls_pump.c" "$bear/build/libbearssl.a" -o pump
ASAN_OPTIONS=detect_leaks=0 python3 "$here/test_tls_ignoring_mfl.py" "$tmp"
