#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
package=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
if [ ! -e hub/page.h ]; then
    python3 "$package/hub/prepare.py" "$tmp"
    cd "$tmp"
fi
set --
for unit in timeouts init def mem memp netif pbuf stats sys tcp tcp_in tcp_out inet_chksum ip ipv4/ip4 ipv4/ip4_addr; do
    set -- "$@" "lwip/src/core/$unit.c"
done
cc -std=c11 -O1 -fsanitize=address,undefined -fno-sanitize-recover \
    -DMDMA_NETWORK=1 -Ihub -Ilwip/src/include -I"$package/src" \
    "$package/tests/test-hub.c" hub/hub.c "$@" -o "$tmp/radio"
"$tmp/radio"
