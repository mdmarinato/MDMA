#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Offline edit checks and parallel FM-1 Emu jobs with short, reproducible reports."""
import argparse
import hashlib
import json
import os
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
import time

TESTS = Path(__file__).resolve().parent
FW = TESTS.parent
ROOT = FW.parent
BUILD = ROOT / "build"
QUICK = ("storage", "project", "studio", "panel", "lab", "performance", "advanced", "access", "mobile", "vocal", "monitor", "router", "usb-playback", "usb-midi-session", "capture", "deck", "input", "input-bt", "input-usb", "bluetooth", "wifi", "network-native", "creative", "cities", "export", "exact", "radio-player", "audio-window-metrics")
MODES = ("studio", "city", "stress", "lab", "eq", "dry", "roll", "live")


def generate(work):
    # Generate into a disposable tree. No SDK, network, or stale table headers.
    (work / "firmware/src").mkdir(parents=True)
    (work / "tools").mkdir()
    subprocess.run(["node", FW / "tools/mdma_patterns.cjs", FW / "stable-v0.5.html"],
                   cwd=work, check=True)
    for table in ("lead", "mix"):
        script = shutil.copy(FW / f"tools/mdma_{table}_tables.py", work / "tools")
        subprocess.run([sys.executable, script], cwd=work, check=True)


def quick_jobs(work):
    selected = os.environ.get("TESTS", "").split() or QUICK
    if set(selected) - set(QUICK):
        raise SystemExit("Choose TESTS from " + " ".join(QUICK))
    jobs = {}
    for name in selected:
        if name in ("export", "exact", "radio-player", "audio-window-metrics"):
            script = "offline-export.mjs" if name == "export" else f"test-{name}.mjs"
            jobs[name] = [["node", "--test", TESTS / script]] if name == "audio-window-metrics" else [["node", TESTS / script]]
            continue
        source = "city-data.c" if name == "cities" else f"test-{name}.c"
        program = work / name
        compile_test = ["cc", "-std=gnu11", "-Werror=implicit-function-declaration",
                        "-I", FW / "src", "-I", work / "firmware/src",
                        TESTS / source, "-lm", "-o", program]
        if os.environ.get("MDMA_PACKED_GROOVE_LAB") == "1":
            compile_test.insert(1,"-DMDMA_PACKED_GROOVE_LAB=1")
        if os.environ.get("MDMA_PACKED_MIX_LAB") == "1":
            compile_test.insert(1,"-DMDMA_PACKED_MIX_LAB=1")
        if os.environ.get("MDMA_PACKED_MELODY_LAB") == "1":
            compile_test.insert(1,"-DMDMA_PACKED_MELODY_LAB=1")
        run = ["node", TESTS / "city-data.mjs", program] if name == "cities" else [program]
        jobs[name] = [compile_test, run]
    if set(selected) - {"export", "exact", "radio-player", "audio-window-metrics"}:
        generate(work)
    return jobs


def emu_jobs(dist, image, work):
    if not all((dist / f).is_file() for f in ("fm1_web.wasm", "jit.js")):
        raise SystemExit("Set EMU_DIR to the directory with fm1_web.wasm and jit.js")
    old = ROOT / "downloads/v0.5.7/mdma-0.5.7.fwsc"
    jobs = {"lcd": [["node", TESTS / "test-lcd.mjs", dist, image]],
            "modes": [["node", TESTS / "test-modes.mjs", dist, image]],
            "op11-mix": [["env", "MDMA_OP11_MIX_SMOKE=1", "node", TESTS / "test-lcd.mjs", dist, image]]}
    for mode in MODES:
        for clock in ("60", "100"):
            if mode == "live":
                jobs[f"{clock}-live"] = [["node", TESTS / "compare-audio.mjs", dist, image,
                                          image, work / f"live-{clock}", "live", clock]]
            else:
                jobs[f"{clock}-{mode}"] = [["node", TESTS / "audio-budget.mjs", dist, image, clock, mode]]
    for clock in ("60", "100"):
        jobs[f"{clock}-profile"] = [["node", TESTS / "playback-profile.mjs", dist, image, clock]]
    jobs["compare"] = [["node", TESTS / "compare-audio.mjs", dist, old, image]]
    jobs["matrix"] = [["node", TESTS / "compare-audio.mjs", dist, image, image, work / "matrix", "matrix"]]
    jobs["migration"] = [["node", TESTS / "previous-point-and-fill.mjs", dist, old, image]]
    return jobs


def run(args):
    started = time.monotonic()
    folder = BUILD / args.mode
    folder.mkdir(parents=True, exist_ok=True)
    report = folder / "results.json"
    report.unlink(missing_ok=True)
    summary = {}
    with TemporaryDirectory() as temp:
        work = Path(temp)
        if args.mode == "quick":
            jobs = quick_jobs(work)
        else:
            manifest = next(FW / file for file in ("development.sha256", "preview.sha256",
                                                  "candidate.sha256", "release.sha256") if (FW / file).is_file())
            expected, filename = manifest.read_text().split()
            image = args.image or BUILD / filename
            if not image.is_file() or hashlib.sha256(image.read_bytes()).hexdigest() != expected:
                raise SystemExit(f"Expected verified {filename}. Build it and check {manifest.name} first.")
            summary.update(firmware=filename, sha256=expected, emulator={
                file: hashlib.sha256((args.dist / file).read_bytes()).hexdigest()
                for file in ("jit.js", "fm1_web.wasm")
            })
            jobs = emu_jobs(args.dist, image, work)

        def execute(name):
            with (folder / (name + ".log")).open("w") as log:
                for command in jobs[name]:
                    result = subprocess.run(command, stdout=log, stderr=subprocess.STDOUT)
                    if result.returncode:
                        return result.returncode
                return 0

        try:
            workers = int(os.environ.get("MDMA_JOBS", min(3, os.cpu_count() or 1)))
            if workers < 1:
                raise ValueError
        except ValueError:
            raise SystemExit("MDMA_JOBS must be a positive integer.")
        with ThreadPoolExecutor(max_workers=workers) as pool:
            results = dict(zip(jobs, pool.map(execute, jobs)))

    failed = [name for name, code in results.items() if code]
    summary.update(seconds=round(time.monotonic()-started, 1), exitCodes=results)
    if args.mode == "bench":
        timing = summary["timing"] = {}
        for clock in ("60", "100"):
            for mode in MODES:
                name = f"{clock}-{mode}"
                if name in failed:
                    continue
                lines = (folder / (name + ".log")).read_text().splitlines()
                rows = [json.loads(line[7:]) for line in lines if line.startswith("TIMING ")]
                if len(rows) != (9 if mode in ("dry", "eq") else 1):
                    failed.append(name)
                    continue
                timing[name] = dict(blocks=sum(r["blocks"] for r in rows),
                                    peakUs=max(r["maxUs"] for r in rows),
                                    margin=min(r["marginPercent"] for r in rows),
                                    late=sum(r["overruns"]+r["editing"] for r in rows))
                target = 10 if clock == "60" else 20
                if any(r["maxUs"] > r["budgetUs"] * (1-target/100) for r in rows):
                    print(f"{name} fell below the {target}% headroom target.")
                    failed.append(name)
            measured = [v for k, v in timing.items() if k.startswith(clock+"-")]
            if measured:
                blocks = sum(v["blocks"] for v in measured)
                print(f'{clock} MHz · {blocks:,} blocks · minimum margin {min(v["margin"] for v in measured):.2f}%')
    summary["failed"] = failed
    report.write_text(json.dumps(summary, indent=2) + "\n")
    print(f'{args.mode} · {len(jobs)-len(failed)}/{len(jobs)} passed in {summary["seconds"]}s · {report}')
    for name in failed:
        log = folder / (name + ".log")
        print(f"FAILED {name} · {log}")
        print("\n".join(log.read_text(errors="replace").splitlines()[-10:])[-1200:])
    return bool(failed)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=("quick", "bench"))
    parser.add_argument("--dist", type=Path, default=Path(os.getenv("EMU_DIR", ".")))
    parser.add_argument("--image", type=Path)
    sys.exit(run(parser.parse_args()))
