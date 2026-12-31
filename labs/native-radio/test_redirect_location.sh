#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
for variant in default native; do
    flags=
    if [ "$variant" = native ]; then flags=-DMDMA_NATIVE_NO_REDIRECT_LOCATION=1; fi
    cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie $flags "$here/test_http.c" -o "$tmp/http"
    ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0} "$tmp/http"
done
