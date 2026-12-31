#!/bin/sh
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cc -std=c11 -O2 -Wall -Wextra -Werror probe.c -o "$tmp/probe"
# Synthetic signal only; never downloads a radio station or music.
for format in '44100 2' '48000 1' '32000 2'; do
  set -- $format
  ffmpeg -nostdin -v error -f lavfi -i "sine=frequency=997:sample_rate=$1:duration=1" -ac "$2" -c:a libmp3lame -b:a 64k -write_xing 0 -id3v2_version 0 "$tmp/test.mp3" -y
  result=$("$tmp/probe" "$tmp/test.mp3")
  echo "$result"
  echo "$result" | grep "hz=$1 channels=$2 " >/dev/null
done
printf 'not an MP3' > "$tmp/junk"
if "$tmp/probe" "$tmp/junk"; then echo 'invalid audio accepted'; exit 1; fi
