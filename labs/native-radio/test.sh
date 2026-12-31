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
cc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=undefined -DMINIMP3_RADIO_SYNTH_CHUNK=6 -DMINIMP3_RADIO_FRAME_LIMIT=1441 -DMINIMP3_RADIO_EXACT_FRAME=1 stream_decode.c -o "$tmp/stream"
cc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=undefined -DMINIMP3_RADIO_SYNTH_CHUNK=6 -DMINIMP3_RADIO_FRAME_LIMIT=1441 -DMINIMP3_RADIO_EXACT_FRAME=1 test_stream_decoder.c -o "$tmp/stream-state"
cc -std=gnu11 -Werror=implicit-function-declaration -I ../../firmware/src ../../firmware/tests/test-network-native.c -lm -o "$tmp/mixer"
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
  "$tmp/stream" --stereo44100 < "$tmp/response" > "$tmp/stereo.pcm"
  python3 - "$tmp/expected.pcm" "$tmp/stereo.pcm" "$1" "$2" <<'PY2'
import pathlib,struct,sys
src,dst,hz,channels=sys.argv[1:]
hz,channels=int(hz),int(channels)
data=pathlib.Path(src).read_bytes()
pcm=struct.unpack('<'+'h'*(len(data)//2),data)
n=len(pcm)//channels
out=[]
for i in range((n*44100+hz-1)//hz):
    at,frac=divmod(i*hz,44100)
    for c in range(2):
        ch=min(c,channels-1)
        a=pcm[at*channels+ch]
        b=pcm[min(at+1,n-1)*channels+ch]
        num=(b-a)*frac
        v=(abs(num)+22050)//44100
        out.append(a+(-v if num<0 else v))
assert pathlib.Path(dst).read_bytes()==struct.pack('<'+'h'*len(out),*out)
print(f'stereo44100 independent reference: {len(out)//2} frames exact')
PY2
  "$tmp/mixer" "$tmp/stereo.pcm"
done
# Reject a stream that ends inside a frame, and a bogus MP3 payload.
python3 - "$tmp/test.mp3" "$tmp/truncated" <<'PY'
import pathlib,sys
p=pathlib.Path(sys.argv[1]).read_bytes()
pathlib.Path(sys.argv[2]).write_bytes(b'HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\n\r\n'+p[:-10])
PY
if "$tmp/stream" < "$tmp/truncated" > "$tmp/bad.pcm"; then echo 'truncated MP3 accepted'; exit 1; fi
if (printf 'HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\n\r\n'; cat "$tmp/junk") | "$tmp/stream" > "$tmp/bad.pcm"; then echo 'junk MP3 accepted'; exit 1; fi

cc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=undefined test_resample.c -o "$tmp/resample"
"$tmp/resample"

cc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=undefined test_dns.c -o "$tmp/dns"
"$tmp/dns"
