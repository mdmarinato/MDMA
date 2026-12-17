#!/bin/sh
set -eu
package=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
ref="$package/stable-v0.5.html"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cc -std=c11 -Ifirmware/hal "$package/tests/test-flash.c" -o "$tmp/flash"
"$tmp/flash"
cc -O1 -std=gnu11 -fsanitize=undefined,address -fno-sanitize-recover -Ifirmware/src "$package/tests/test-lab.c" -lm -o "$tmp/lab"
"$tmp/lab"
cc -O1 -std=gnu11 -Ifirmware/src "$package/tests/test-controls.c" -lm -o "$tmp/controls"
"$tmp/controls"
cc -O1 -std=gnu11 -Ifirmware/src "$package/tests/city-data.c" -o "$tmp/cities"
node "$package/tests/city-data.mjs" "$tmp/cities"
node "$package/tests/pattern-reference.cjs" "$ref" firmware/src
cc -O2 -std=c11 -fsanitize=undefined -fno-sanitize-recover -Ifirmware/src "$package/tests/test-integration.c" -o "$tmp/integration"
"$tmp/integration"
cc -O2 -std=gnu11 -fsanitize=undefined -fno-sanitize-recover -Ifirmware/src "$package/tests/test-tour.c" -lm -o "$tmp/tour"
"$tmp/tour"
"$tmp/tour" guard
cc -O1 -std=gnu11 -fsanitize=undefined,address -fno-sanitize-recover -Ifirmware/src "$package/tests/test-panel.c" -lm -o "$tmp/panel"
"$tmp/panel"
cc -O2 -std=gnu11 -Ifirmware/src "$package/tests/test-skins.c" -lm -o "$tmp/skins"
"$tmp/skins" prisma > "$tmp/prisma.bin"
"$tmp/skins" switch > "$tmp/switch.bin"
cmp "$tmp/prisma.bin" "$tmp/switch.bin"
echo "Live skin switching preserved menu state, stereo PCM and city data"
cc -O1 -std=gnu11 -fsanitize=undefined,address -fno-sanitize-recover -Ifirmware/src "$package/tests/test-performance.c" -lm -o "$tmp/performance"
"$tmp/performance"
cc -O2 -Ifirmware/hal -Ifirmware/src -Ifirmware/gen "$package/tests/test-midi.c" -o "$tmp/midi"
"$tmp/midi"
cc -O2 -Ifirmware/src "$package/tests/stage-reference.c" -o "$tmp/stage"
node "$package/tests/stage-reference.cjs" "$ref" "$tmp/stage"
cc -O2 -Ifirmware/src "$package/tests/lead-pitch-trajectory.c" -lm -o "$tmp/pitch"
"$tmp/pitch"
"$tmp/pitch" grid
cc -O2 -Ifirmware/src "$package/tests/lead-reference.c" -o "$tmp/lead"
for city in 0 1 2; do node "$package/tests/lead-reference.cjs" "$ref" "$tmp/lead" "$city"; done
for mode in alien offset sync band linear; do node "$package/tests/lead-reference.cjs" "$ref" "$tmp/lead" 0 "$mode"; done
cc -O1 -std=gnu11 -fsanitize=undefined,address -fno-sanitize-recover -Ifirmware/src "$package/tests/test-eq.c" -lm -o "$tmp/eq"
"$tmp/eq"
if [ "$#" -gt 0 ]; then
  read -r checksum filename < "$package/release.sha256"
  fw="${2:-$PWD/build/$filename}"
  test -s "$fw" || { echo "Build the release first or provide the firmware path." >&2; exit 1; }
  node "$package/tests/test-lcd.mjs" "$1" "$fw"
  for clock in 60 100; do
    node "$package/tests/playback-profile.mjs" "$1" "$fw" "$clock"
    for mode in dry eq roll stress lab; do
      node "$package/tests/audio-budget.mjs" "$1" "$fw" "$clock" "$mode"
    done
  done
  node "$package/tests/compare-audio.mjs" "$1" "$package/../downloads/v0.5.7/mdma-0.5.7.fwsc" "$fw"
  node "$package/tests/compare-audio.mjs" "$1" "$fw" "$fw" "$tmp/matrix" matrix
  node "$package/tests/previous-point-and-fill.mjs" "$1" "$package/../downloads/v0.5.7/mdma-0.5.7.fwsc" "$fw"
fi
