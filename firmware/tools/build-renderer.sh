#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Usage: build-renderer.sh prepared-Dinghy-dir output.wasm
set -eu
tools=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
"${ZIG:-zig}" cc -target wasm32-freestanding -Oz -nostdlib -fno-builtin \
  -I"$1/firmware/src" "$tools/render.c" -Wl,--no-entry -Wl,--export-memory \
  -Wl,--export=record_ptr -Wl,--export=start -Wl,--export=render \
  -Wl,--export=event_count -Wl,--export=events_ptr -Wl,--export=ends_ptr -Wl,--strip-all -o "$2"
