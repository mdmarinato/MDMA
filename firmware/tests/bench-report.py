#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Print the Markdown measurements for this checkout's verified emulator run."""
import hashlib
import json
from pathlib import Path

from run import BUILD, FW, MODES


def read_report():
    manifest = next(FW / file for file in ("development.sha256", "preview.sha256",
                                                  "candidate.sha256", "release.sha256") if (FW / file).is_file())
    sha, name = manifest.read_text().split()
    report = BUILD / "bench/results.json"
    if not report.is_file():
        raise SystemExit("No finished benchmark. Run make emulator first.")
    data = json.loads(report.read_text())
    image = BUILD / name
    if (data["firmware"] != name or data["sha256"] != sha or not image.is_file()
            or hashlib.sha256(image.read_bytes()).hexdigest() != sha):
        raise SystemExit("The benchmark, manifest and local firmware must match. Run make emulator.")
    expected = {f"{clock}-{mode}" for clock in (60, 100) for mode in MODES}
    required = expected | {"lcd", "modes", "60-profile", "100-profile", "compare", "matrix", "migration"}
    if (data["failed"] or set(data["timing"]) != expected or not required <= data["exitCodes"].keys()
            or any(data["exitCodes"].values()) or any(v["late"] for v in data["timing"].values())):
        raise SystemExit("Incomplete or failed benchmark. Inspect build/bench before publishing.")
    return data


def cell(row):
    return f"{row['peakUs']:,.2f} µs | {row['margin']:.2f}% | {row['blocks']:,}"


def main():
    data = read_report()
    timing = data["timing"]
    print(f"`{data['firmware']}` · SHA-256 `{data['sha256']}`\n")
    print("| Workload | 60 MHz peak | Margin | Blocks | 100 MHz peak | Margin | Blocks |")
    print("| --- | ---: | ---: | ---: | ---: | ---: | ---: |")
    for mode in ("dry", "eq", "roll", "stress", "lab", "studio", "city", "live"):
        name = {"city": "City 16", "eq": "EQ"}.get(mode, mode.title())
        print(f"| {name} | {cell(timing['60-'+mode])} | {cell(timing['100-'+mode])} |")
    total = sum(row["blocks"] for row in timing.values())
    print(f"\n{len(data['exitCodes'])} emulator jobs passed with zero late blocks in {total:,} timed blocks.")
    for clock in (60, 100):
        lowest = min(timing[f"{clock}-{mode}"]["margin"] for mode in MODES)
        print(f"Minimum margin at {clock} MHz was {lowest:.2f}%.")


if __name__ == "__main__":
    main()
