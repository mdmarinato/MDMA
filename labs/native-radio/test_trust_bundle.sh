#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Usage: pinned BearSSL path [target toolchain [disposable narrow and broad output objects]]
set -eu
test "$#" -ge 1 && test "$#" -le 4
bear=$(CDPATH= cd -- "$1" && pwd)
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
root=$(CDPATH= cd -- "$here/../.." && pwd)
test "$(git -C "$bear" rev-parse HEAD)" = 8ef7680081c61b486622f2d983c0d3d21e83caad
test -z "$(git -C "$bear" status --porcelain)"
if [ ! -x "$bear/build/brssl" ]; then make -C "$bear" -j4 >/dev/null; fi
if [ "$#" -ge 2 ]; then tc=$(CDPATH= cd -- "$2" && pwd); fi
if [ "$#" -ge 3 ]; then case "$3" in /*) ;; *) echo 'output must be absolute path' >&2; exit 2;; esac; fi
if [ "$#" = 4 ]; then case "$4" in /*) ;; *) exit 2;; esac; fi
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
for i in 1 2 3 4 5 6 7 8; do
    openssl req -x509 -newkey ec -pkeyopt ec_paramgen_curve:P-256 -nodes -keyout "root$i.key" -out "root$i.pem" -days 1 -subj "/CN=MDMA fixture root $i" -addext 'basicConstraints=critical,CA:TRUE' -addext 'keyUsage=critical,keyCertSign,cRLSign' >/dev/null 2>&1
done
openssl req -x509 -newkey ec -pkeyopt ec_paramgen_curve:P-384 -nodes -keyout wide.key -out wide.pem -days 1 -subj '/CN=wide' -addext 'basicConstraints=critical,CA:TRUE' -addext 'keyUsage=critical,keyCertSign,cRLSign' >/dev/null 2>&1
openssl req -x509 -newkey ec -pkeyopt ec_paramgen_curve:P-256 -nodes -keyout leaf.key -out leaf.pem -days 1 -subj '/CN=leaf' -addext 'basicConstraints=critical,CA:FALSE' >/dev/null 2>&1
openssl req -x509 -newkey ec -pkeyopt ec_paramgen_curve:P-521 -nodes -keyout p521.key -out p521.pem -days 1 -subj '/CN=p521' -addext 'basicConstraints=critical,CA:TRUE' -addext 'keyUsage=critical,keyCertSign,cRLSign' >/dev/null 2>&1
openssl req -x509 -newkey rsa:2048 -nodes -keyout rsa.key -out rsa.pem -days 1 -subj '/CN=rsa' -addext 'basicConstraints=critical,CA:TRUE' -addext 'keyUsage=critical,keyCertSign,cRLSign' >/dev/null 2>&1
python3 - "$here/gen_trust_bundle.py" "$bear/build/brssl" <<'PY'
import hashlib,json,pathlib,subprocess,sys
gen,brssl=sys.argv[1:]
def entry(file):
    der=subprocess.check_output(["openssl","x509","-in",file,"-outform","DER"])
    return {"file":file,"sha256":hashlib.sha256(der).hexdigest()}
def run(rows,output,ok,profile="narrow"):
    pathlib.Path("manifest.json").write_text(json.dumps(rows))
    p=subprocess.run([sys.executable,gen,"--profile",profile,"manifest.json",brssl,output],capture_output=True)
    assert (p.returncode==0)==ok,p.stderr
    assert pathlib.Path(output).exists()==ok
roots=[entry(f"root{i}.pem") for i in range(1,9)]
run(roots,"generated.h",True)
run([dict(roots[0],sha256="0"*64)],"bad-hash.h",False)
run([roots[0],roots[0]],"duplicate.h",False)
run([entry("wide.pem")],"wide.h",False)
run([entry("leaf.pem")],"leaf.h",False)
run(roots+[roots[0]],"over-count.h",False)
run([dict(roots[0],file="../root1.pem")],"outside.h",False)
pathlib.Path("manifest.json").write_text(json.dumps(roots))
before=pathlib.Path("generated.h").read_bytes()
p=subprocess.run([sys.executable,gen,"manifest.json",brssl,"generated.h"],capture_output=True)
assert p.returncode!=0 and pathlib.Path("generated.h").read_bytes()==before
pathlib.Path("mixed.pem").write_bytes(pathlib.Path("root1.pem").read_bytes()+b"extra")
run([dict(roots[0],file="mixed.pem")],"mixed.h",False)
run(roots[:5]+[entry("wide.pem"),entry("p521.pem"),entry("rsa.pem")],"broad.h",True,"broad")
run([entry("rsa.pem")],"narrow-rsa.h",False)
run([entry("leaf.pem")],"broad-leaf.h",False,"broad")
print("explicit root manifest fingerprint, CA, algorithm, count, duplicate and path gates passed")
PY
cat >probe.c <<'SOURCE'
#include "bearssl.h"
#include "tls_profile.h"
#ifdef BROAD_FIXTURE
#include "broad.h"
#else
#include "generated.h"
#endif
const br_x509_trust_anchor *mdma_lab_fixture_ca(size_t *n){*n=TAs_NUM;return TAs;}
#ifndef TARGET
#include <assert.h>
#include <stdio.h>
int main(void){size_t n=0;const br_x509_trust_anchor *a=mdma_lab_fixture_ca(&n);assert(n==8);
assert(radio_tls_anchors_valid(a,n));
#ifdef BROAD_FIXTURE
assert(a[5].pkey.key.ec.curve==BR_EC_secp384r1&&a[6].pkey.key.ec.curve==BR_EC_secp521r1&&a[7].pkey.key_type==BR_KEYTYPE_RSA);
br_x509_trust_anchor bad=a[7];unsigned char e[]={2};bad.pkey.key.rsa.e=e;bad.pkey.key.rsa.elen=1;assert(!radio_tls_anchors_valid(&bad,1));
puts("eight generated mixed P256/P384/P521/RSA anchors validated");
#else
for(size_t i=0;i<n;i++)assert(a[i].pkey.key_type==BR_KEYTYPE_EC&&a[i].pkey.key.ec.curve==BR_EC_secp256r1);
puts("eight real generated BearSSL P-256 anchor records validated");
#endif
}
#endif
SOURCE
for profile in narrow broad; do
    flags=-DMDMA_TLS_P256_ONLY
    if [ "$profile" = broad ]; then flags=-DBROAD_FIXTURE; fi
    cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie $flags -I"$here" -I"$bear/inc" probe.c -o probe
    ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0} ./probe
done
if [ "$#" -ge 2 ]; then
    for profile in narrow broad; do
        flags=-DMDMA_TLS_P256_ONLY
        if [ "$profile" = broad ]; then flags=-DBROAD_FIXTURE; fi
        "$tc/pi32v2/bin/clang" -target pi32v2 -Os -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -DTARGET $flags -I"$here" -I"$root/firmware/hub/freestanding" -I"$bear/inc" -c probe.c -o "$profile.o"
        "$tc/common/bin/objdump" -h "$profile.o" | python3 -c 'import sys,re;s=sys.stdin.read();print(sys.argv[1],"eight fixture roots unlinked target table/code",sum(int(x,16) for x in re.findall(r"^\s*\d+\s+\.(?:text|rodata)(?:\.[^ ]+)?\s+([0-9a-f]+)\s",s,re.M)),"B; not a real CA bundle")' "$profile"
    done
fi
if [ "$#" -ge 3 ]; then test ! -e "$3"; cp narrow.o "$3"; fi
if [ "$#" = 4 ]; then test ! -e "$4"; cp broad.o "$4"; fi
