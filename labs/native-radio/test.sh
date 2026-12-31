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
cc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=undefined test_route.c -o "$tmp/route"
"$tmp/route"
cc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=undefined test_http.c -o "$tmp/http"
"$tmp/http"
cc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=undefined http_extract.c -o "$tmp/extract"
python3 - "$tmp/test.mp3" "$tmp/response" <<'PY'
import pathlib,sys
src=pathlib.Path(sys.argv[1]).read_bytes()
with open(sys.argv[2],'wb') as f:
    f.write(b'HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\nTransfer-Encoding: chunked\r\n\r\n')
    for at in range(0,len(src),113):
        c=src[at:at+113]
        f.write(f'{len(c):x}\r\n'.encode()+c+b'\r\n')
    f.write(b'0\r\n\r\n')
PY
"$tmp/extract" < "$tmp/response" > "$tmp/extracted.mp3"
cmp "$tmp/test.mp3" "$tmp/extracted.mp3"
"$tmp/probe" "$tmp/extracted.mp3"
cc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=undefined test_ingest.c -o "$tmp/ingest"
"$tmp/ingest"
cc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=undefined stream_decode.c -o "$tmp/stream"
cc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=undefined test_stream_decoder.c -o "$tmp/stream-state"
for format in '44100 2' '48000 1' '32000 2' '22050 1' '11025 1'; do
  set -- $format
  ffmpeg -nostdin -v error -f lavfi -i "sine=frequency=997:sample_rate=$1:duration=1" -ac "$2" -c:a libmp3lame -b:a 64k -write_xing 0 -id3v2_version 0 "$tmp/test.mp3" -y
  "$tmp/probe" "$tmp/test.mp3" "$tmp/expected.pcm"
  python3 - "$tmp/test.mp3" "$tmp/response" <<'PY'
import pathlib,sys
src=pathlib.Path(sys.argv[1]).read_bytes()
with open(sys.argv[2],'wb') as f:
    f.write(b'HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\nTransfer-Encoding: chunked\r\n\r\n')
    # Start mid-stream with garbage; sync must wait for complete headers.
    data=b'x'*700+src
    for at in range(0,len(data),101):
        c=data[at:at+101]
        f.write(f'{len(c):x}\r\n'.encode()+c+b'\r\n')
    f.write(b'0\r\n\r\n')
PY
  "$tmp/stream" < "$tmp/response" > "$tmp/actual.pcm"
  cmp "$tmp/expected.pcm" "$tmp/actual.pcm"
  "$tmp/stream-state" "$tmp/test.mp3"
done
# Reject a stream that ends inside a frame, and a bogus MP3 payload.
python3 - "$tmp/test.mp3" "$tmp/truncated" <<'PY'
import pathlib,sys
p=pathlib.Path(sys.argv[1]).read_bytes()
pathlib.Path(sys.argv[2]).write_bytes(b'HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\n\r\n'+p[:-10])
PY
if "$tmp/stream" < "$tmp/truncated" > "$tmp/bad.pcm"; then echo 'truncated MP3 accepted'; exit 1; fi
if (printf 'HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\n\r\n'; cat "$tmp/junk") | "$tmp/stream" > "$tmp/bad.pcm"; then echo 'junk MP3 accepted'; exit 1; fi
