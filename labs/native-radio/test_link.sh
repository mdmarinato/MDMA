#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Source-only checkout if no prepared pinned router tree supplied.
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
rev=db71f370aa3b327e298b818855ba952dd3b9948f
if [ "$#" -eq 0 ]; then
    git init -q "$tmp/router"
    git -C "$tmp/router" fetch -q --depth=1 https://github.com/maxravedj/fm1-audio-router.git "$rev"
    git -C "$tmp/router" checkout -q --detach FETCH_HEAD
    set -- "$tmp/router"
fi
test "$(git -C "$1" rev-parse HEAD)" = "$rev"
test -z "$(git -C "$1" status --porcelain)"
flags=
if [ "${MDMA_NATIVE_EARLY_ARP_LAB:-0}" = 1 ]; then flags="-DMDMA_NATIVE_ONLY_LAB=1 -DMDMA_NATIVE_EARLY_ARP_LAB=1"; fi
cc $flags -std=c11 -O1 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover -I "$1/src/wifi" "$here/test_link.c" -o "$tmp/test"
"$tmp/test"
