#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
test "$#" = 1
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
bear=$(CDPATH= cd -- "$1" && pwd)
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie -I"$bear/inc" "$here/test_radio_calendar.c" -o "$tmp/test"
python3 - "$tmp" <<'PY'
import datetime, pathlib, random, sys
rng=random.Random(99123)
first=datetime.date(1970,1,1).toordinal()
last=datetime.date(9999,12,31).toordinal()
with (pathlib.Path(sys.argv[1])/"dates").open("w") as f:
    for _ in range(50000):
        x=rng.randint(first,last);d=datetime.date.fromordinal(x)
        h,m,s=rng.randrange(24),rng.randrange(60),rng.randrange(60)
        print(d.year,d.month,d.day,h,m,s,x+365,h*3600+m*60+s,file=f)
PY
ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0} "$tmp/test" <"$tmp/dates"
