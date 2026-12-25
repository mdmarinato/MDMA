#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
: "${EMU_DIR:?Set EMU_DIR to the directory containing jit.js and fm1_web.wasm}"
for file in development preview candidate release; do
    manifest="firmware/$file.sha256"
    if test -f "$manifest"; then break; fi
done
read -r digest image < "$manifest"
(cd build && printf '%s  %s\n' "$digest" "$image" | sha256sum -c -)
out="build/panel/$digest"
node firmware/tests/test-modes.mjs "$EMU_DIR" "build/$image" "$out/modes"
# Keep V8 background compilation from stalling teardown of short LCD runs.
for scenario in STRIP_NAV LIST SESSION_VU SESSION_MOD SESSION_ARP GLOBAL STAGE EMPTY_SAMPLE VOCAL_SEQ MASTER_FX CITY_SOUND SAVE_WITH_VOCAL CLOCK_LOSS OP11_STAGE MIDI_RELEASE BACKUP_DURING_PLAY DISPLAY FACTORY; do
    env "MDMA_${scenario}_SMOKE=1" node --single-threaded firmware/tests/test-lcd.mjs "$EMU_DIR" "build/$image" "$out/$scenario"
done
MDMA_FACTORY_SMOKE=1 MDMA_FACTORY_UNKNOWN=1 node --single-threaded firmware/tests/test-lcd.mjs "$EMU_DIR" "build/$image" "$out/FOREIGN"
