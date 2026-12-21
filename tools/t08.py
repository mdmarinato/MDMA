# SPDX-License-Identifier: GPL-3.0-only
"""Compare two indexed, single-clock beat captures. See docs/revisao-2/clock.md."""

import argparse
import csv
import json
import math
from pathlib import Path
from statistics import mean
import subprocess
import sys
from tempfile import TemporaryDirectory


def read_events(rows, count):
    if next(rows, None) != ["beat", "frame"]:
        raise ValueError("Expected header beat,frame")
    events = {}
    previous, last = -1, 0
    for index, timestamp in rows:
        beat, frame = int(index), int(timestamp)
        if not 1 <= beat <= count or frame < 0 or frame <= previous:
            raise ValueError("Check beat bounds and strictly increasing frame numbers")
        if beat < last:
            raise ValueError("Beat indices must be nondecreasing")
        events.setdefault(beat, []).append(frame)
        previous, last = frame, beat
    return events


def counts(events, count):
    duplicates = {i: len(group) - 1 for i, group in events.items() if len(group) > 1}
    return {"missing": count - len(events), "extra_by_beat": duplicates}


def segment(beats, ref, fm, rate, offset):
    first = beats[0]
    x = [(ref[i][0] - ref[first][0]) / (60 * rate) for i in beats]
    y = [(fm[i][0] - ref[i][0] - offset) * 1000 / rate for i in beats]
    result = {"first_beat": first, "last_beat": beats[-1], "duration_s": x[-1] * 60,
              "phase_ms": y}
    if len(beats) < 3:
        return dict(result, fit=None)
    avg_x, avg_y = mean(x), mean(y)
    slope = sum((t - avg_x) * (v - avg_y) for t, v in zip(x, y)) / sum((t - avg_x)**2 for t in x)
    residuals = sorted(abs(v - avg_y - slope * (t - avg_x)) for t, v in zip(x, y))
    span = len(beats) - 1
    period = (ref[beats[-1]][0] - ref[first][0]) / (rate * span)
    result["phase_beats"] = [v / (period * 1000) for v in y]
    result["fit"] = {
        "reference_bpm": 60 / period,
        "fm1_bpm": 60 * rate * span / (fm[beats[-1]][0] - fm[first][0]),
        "drift_ms_per_min": slope,
        "residual_abs_p95_ms": residuals[math.ceil(0.95 * len(beats)) - 1],
        "residual_abs_max_ms": residuals[-1],
    }
    return result


def analyze(ref, fm, count, rate, offset):
    paired = sorted(i for i in ref.keys() & fm.keys() if len(ref[i]) == len(fm[i]) == 1)
    groups = []
    for i in paired:
        if not groups or groups[-1][-1] + 1 != i:
            groups.append([])
        groups[-1].append(i)
    segments = [segment(g, ref, fm, rate, offset) for g in groups]
    return {"expected_beats": count, "rate_hz": rate, "offset_frames": offset,
            "reference": counts(ref, count), "fm1": counts(fm, count),
            "paired_beats": len(paired),
            "initial_delay_ms": segments[0]["phase_ms"][0] if paired[:1] == [1] else None,
            "segments": segments}


def self_test_cli():
    # 120 BPM at 48 kHz, with 480 frames of phase after channel calibration.
    with TemporaryDirectory() as temp:
        ref, fm = (Path(temp) / name for name in ("ref.csv", "fm1.csv"))
        period = 24000
        beats = range(1, 11)
        clean = [(i, (i-1)*period) for i in beats]
        take = [(i, (i-1)*period+580) for i in beats]

        def write(path, rows):
            with path.open("w", newline="", encoding="utf-8") as out:
                writer = csv.writer(out)
                writer.writerow(("beat", "frame"))
                writer.writerows(rows)

        def run(expected):
            result = subprocess.run(
                [sys.executable, __file__, ref, fm, "--rate", "48000", "--beats", "10", "--offset", "100"],
                check=False, capture_output=True, text=True)
            assert result.returncode == expected, result.stderr or result.stdout
            if expected == 2:
                assert not result.stdout and "strictly increasing" in result.stderr
                return None
            return json.loads(result.stdout)

        write(ref, clean)
        write(fm, take)
        report = run(0)
        assert report["paired_beats"] == 10 and report["initial_delay_ms"] == 10
        assert report["segments"][0]["fit"]["drift_ms_per_min"] == 0
        write(ref, clean[:7] + [(7, 6*period+1)] + clean[7:])
        write(fm, [row for row in take if row[0] != 4])
        report = run(1)
        segments = report["segments"]
        assert report["paired_beats"] == 8 and report["initial_delay_ms"] == 10
        assert report["reference"] == {"missing": 0, "extra_by_beat": {"7": 1}}
        assert report["fm1"] == {"missing": 1, "extra_by_beat": {}}
        assert [(s["first_beat"], s["last_beat"]) for s in segments] == [(1, 3), (5, 6), (8, 10)]
        assert segments[1]["fit"] is None
        for fit in (segments[0]["fit"], segments[2]["fit"]):
            assert fit["reference_bpm"] == fit["fm1_bpm"] == 120
            assert fit["drift_ms_per_min"] == fit["residual_abs_max_ms"] == 0
        write(ref, [(1, 10), (2, 9)])
        run(2)


def self_test():
    # 120 BPM at 44.1 kHz. Internal steps truncate to 5512 frames.
    header = ["beat", "frame"]
    ref = read_events(iter([header] + [(i+1, 22050*i) for i in range(3601)]), 3601)
    fm = read_events(iter([header] + [(i+1, 22048*i+451) for i in range(3601)]), 3601)
    report = analyze(ref, fm, 3601, 44100, 10)
    run, = report["segments"]
    assert report["initial_delay_ms"] == 10 and run["duration_s"] == 1800
    assert math.isclose(run["fit"]["drift_ms_per_min"], -240000/44100)
    assert run["fit"]["residual_abs_max_ms"] < 1e-9
    del fm[1], fm[6]
    fm[10].append(fm[10][0]+1)
    report = analyze(ref, fm, 3601, 44100, 10)
    assert report["initial_delay_ms"] is None and report["fm1"]["missing"] == 2
    assert report["fm1"]["extra_by_beat"] == {10: 1}
    assert [(s["first_beat"], s["last_beat"]) for s in report["segments"]] == [(2, 5), (7, 9), (11, 3601)]
    for events in [[(0, 1)], [(1, 2), (2, 1)], [(2, 1), (1, 2)]]:
        try:
            read_events(iter([header] + events), 2)
        except ValueError:
            continue
        raise AssertionError("Invalid timeline accepted")
    self_test_cli()
    print("T08 synthetic checks passed (44.1 kHz analysis, 48 kHz CLI)")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("files", nargs="*", metavar="CSV")
    parser.add_argument("--rate", type=float)
    parser.add_argument("--beats", type=int)
    parser.add_argument("--offset", type=float, default=0)
    args = parser.parse_args()
    if args.self_test:
        if not __debug__:
            parser.error("Run self-test without Python optimization")
        return self_test()
    if (len(args.files) != 2 or not args.rate or args.rate <= 0 or not math.isfinite(args.rate)
            or not args.beats or args.beats < 3 or not math.isfinite(args.offset)):
        parser.error("Supply reference.csv fm1.csv --rate HZ --beats COUNT [--offset FRAMES]")
    streams = []
    try:
        for path in args.files:
            with open(path, newline="", encoding="utf-8-sig") as source:
                streams.append(read_events(csv.reader(source, strict=True), args.beats))
        report = analyze(*streams, args.beats, args.rate, args.offset)
        print(json.dumps(report, allow_nan=False))
    except (OSError, ValueError, csv.Error, ArithmeticError) as exc:
        parser.error(str(exc))
    return int(report["paired_beats"] != args.beats)


if __name__ == "__main__":
    raise SystemExit(main())
