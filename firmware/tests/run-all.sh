#!/bin/sh
set -eu
package=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
ref="$package/stable-v0.5.html"
cc() { command cc -Werror=implicit-function-declaration "$@"; }
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
# Run the single-invocation C suites with the same sanitizer settings.
run_sanitized() {
  name=$1
  cc -O1 -std=gnu11 -fsanitize=undefined,address -fno-sanitize-recover \
    -Ifirmware/src "$package/tests/test-$name.c" -lm -o "$tmp/$name"
  "$tmp/$name"
}

cc -std=c11 -Ifirmware/hal "$package/tests/test-flash.c" -o "$tmp/flash"
"$tmp/flash"
run_sanitized storage
run_sanitized lab
run_sanitized project
run_sanitized studio
run_sanitized advanced
run_sanitized access
run_sanitized mobile
run_sanitized vocal
run_sanitized monitor
run_sanitized router
run_sanitized usb-playback
run_sanitized usb-midi-session
# The RC host suite exercises Labs and licensed DSP without opening devices.
make -C "$(dirname "$package")" rc-host visual-host
run_sanitized capture
run_sanitized deck
run_sanitized input
run_sanitized input-bt
run_sanitized input-usb
run_sanitized bluetooth
run_sanitized wifi
run_sanitized network-native
run_sanitized creative
"$package/tests/run-hub.sh"
cc -O2 -std=gnu11 -fsanitize=undefined -fno-sanitize-recover -Ifirmware/src "$package/tests/test-response.c" -lm -o "$tmp/response"
"$tmp/response"
cc -O1 -std=gnu11 -Ifirmware/src "$package/tests/test-controls.c" -lm -o "$tmp/controls"
"$tmp/controls"
cc -O1 -std=gnu11 -Ifirmware/src "$package/tests/city-data.c" -o "$tmp/cities"
node "$package/tests/city-data.mjs" "$tmp/cities"
node --test "$package/tests/test-audio-window-metrics.mjs" "$package/tests/test-linked-elf.mjs"
node "$package/tests/offline-export.mjs"
node "$package/tests/pattern-reference.cjs" "$ref" firmware/src
cc -O2 -std=c11 -fsanitize=undefined -fno-sanitize-recover -Ifirmware/src "$package/tests/test-integration.c" -o "$tmp/integration"
"$tmp/integration"
cc -O2 -std=gnu11 -fsanitize=undefined -fno-sanitize-recover -Ifirmware/src "$package/tests/test-tour.c" -lm -o "$tmp/tour"
"$tmp/tour"
"$tmp/tour" guard
run_sanitized panel
cc -O2 -std=gnu11 -Ifirmware/src "$package/tests/test-skins.c" -lm -o "$tmp/skins"
"$tmp/skins" prisma > "$tmp/prisma.bin"
"$tmp/skins" switch > "$tmp/switch.bin"
cmp "$tmp/prisma.bin" "$tmp/switch.bin"
echo "Live skin switching preserved menu state, stereo PCM and city data"
run_sanitized performance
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
run_sanitized eq
# Exercise the pinned HAL and cross-contract fixtures without a device.
python3 -B "$package/tests/stage4-regressions.py" --dinghy "$PWD"
# Host numerical evidence only; no hardware FFT or production change.
cc -O1 -g -fsanitize=undefined -fno-sanitize-recover=all -std=c11 -Wall -Wextra -Werror -Wno-unused-function "$package/tests/scope-fft-bench.c" -lm -o "$tmp/scope-fft-bench"
"$tmp/scope-fft-bench"
if [ "$#" -gt 0 ]; then
  manifest="$package/release.sha256"
  if [ -f "$package/candidate.sha256" ]; then manifest="$package/candidate.sha256"; fi
  if [ -f "$package/preview.sha256" ]; then manifest="$package/preview.sha256"; fi
  if [ -f "$package/development.sha256" ]; then manifest="$package/development.sha256"; fi
  read -r checksum filename < "$manifest"
  fw="${2:-$PWD/build/$filename}"
  test -s "$fw" || { echo "Build the release first or provide the firmware path." >&2; exit 1; }
  python3 "$package/tests/run.py" bench --dist "$1" --image "$fw"
fi
