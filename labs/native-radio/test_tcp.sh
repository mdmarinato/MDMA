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
cc -std=c11 -O1 -fsanitize=undefined -fno-sanitize-recover -Ihub -Ilwip/src/include "$here/test_tcp_client.c" "$@" -o "$tmp/test"
"$tmp/test"
