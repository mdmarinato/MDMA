#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Prepare a fresh Dinghy checkout for each MDMA build or test run."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import shutil
import subprocess
import sys
import tempfile

from memory_report import measure
from build_evidence import archive, sha256


FIRMWARE = Path(__file__).resolve().parent
OUT = FIRMWARE.parent / "build"
CACHE = Path(os.getenv("XDG_CACHE_HOME") or Path.home() / ".cache") / "mdma"
ROUTER_URL = "https://github.com/maxravedj/fm1-audio-router.git"
ROUTER_REV = "db71f370aa3b327e298b818855ba952dd3b9948f"
TOOLCHAIN = "toolchain-20260730.1"
ARCHIVE = TOOLCHAIN + ".tar.xz"
MIRROR = "https://github.com/DimmKirr/setup-fm1-toolchain/releases/download"
ARCHIVE_HASH = "d3fc3be92cfc07ccb0ac682b3b2e41e4d14593426067e6c3c6e908db2f90c0e0"
SDK_REV = "d179b4484759423312073f5fbb232501aa491047"
SDK_URL = f"https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK/raw/{SDK_REV}"
SDK_PATH = Path("cpu/wl82/tools")
SDK_FILES = {
    "uboot.boot": "4e3b4c220dc96641cb5a723f41e68ce41d5261ae9434bb33fbd7f2c59976ded4",
    "cfg_tool.bin": "276579954f076886a6a7694f65dc71c034a63a2c204b76749065c0ac7b010d1b",
    "cfg/eq_cfg_hw.bin": "41167491bffed4651750719c973d2758adeb9021a5670d02d6a53c85ed80ea7d",
}


def release():
    # A test build must never borrow the published version or overwrite its digest.
    manifest = next(FIRMWARE / name for name in ("development.sha256", "preview.sha256", "candidate.sha256", "release.sha256")
                    if (FIRMWARE / name).is_file())
    entry = manifest.read_text().strip()
    match = re.fullmatch(r"([0-9a-f]{64})  mdma-(\d+\.\d+\.\d+(?:-rc[0-9]+)?)\.fwsc", entry)
    if not match or (manifest.name == "release.sha256" and "-rc" in match[2]):
        raise SystemExit(f"Invalid firmware version or digest in {manifest}")
    if manifest.name != "release.sha256":
        stable = (FIRMWARE / "release.sha256").read_text().split()[1]
        if stable == "mdma-" + match[2] + ".fwsc":
            raise SystemExit("Test firmware must have a distinct version")
    return match.groups()


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def check_file(path, expected):
    if not path.is_file() or digest(path) != expected:
        raise SystemExit(f"File missing or SHA-256 mismatch: {path}")


def fetch(url, path, expected):
    if path.is_file():
        check_file(path, expected)
        return
    print(f"Downloading {url}", flush=True)
    path.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=path.parent) as stage:
        pending = Path(stage) / path.name
        subprocess.run(["curl", "--fail", "--location", "--silent", "--show-error",
                        "--proto", "=https", "--retry", "3", "--max-time", "180",
                        "--output", pending, url], check=True)
        check_file(pending, expected)
        pending.replace(path)


def check_tools(mode):
    tools = ["git", "node"]
    if mode != "build":
        tools.append("cc")
    if mode != "test":
        if not os.getenv("JIELI_TOOLCHAIN"):
            tools.extend(["curl", "tar", "xz"])
        elif not os.getenv("AC79_SDK"):
            tools.append("curl")
        if platform.system() != "Linux" or platform.machine() != "x86_64":
            tools.append("docker")
        try:
            import PIL
        except ImportError:
            raise SystemExit("Install Pillow for python3 before compiling firmware.")
    missing = [cmd for cmd in tools if not shutil.which(cmd)]
    if missing:
        raise SystemExit("Missing build tools: " + ", ".join(missing))
    if mode == "emulator":
        folder = os.getenv("EMU_DIR")
        if not folder or not all((Path(folder) / name).is_file() for name in ("jit.js", "fm1_web.wasm")):
            raise SystemExit("Set EMU_DIR to the directory containing jit.js and fm1_web.wasm.")


def dependencies(work):
    # User-supplied toolchains stay untouched. Only the downloaded archive is unpacked.
    sdk = Path(os.getenv("AC79_SDK") or CACHE / SDK_REV).resolve()
    for name, expected in SDK_FILES.items():
        path = sdk / SDK_PATH / name
        if os.getenv("AC79_SDK") or (work is None and path.exists()):
            check_file(path, expected)
        elif work:
            fetch(f"{SDK_URL}/{SDK_PATH}/{name}", path, expected)
    if os.getenv("JIELI_TOOLCHAIN"):
        compiler = Path(os.environ["JIELI_TOOLCHAIN"]).resolve()
    elif work:
        archive = CACHE / ARCHIVE
        fetch(f"{MIRROR}/{TOOLCHAIN}/{ARCHIVE}", archive, ARCHIVE_HASH)
        subprocess.run(["tar", "-xJf", archive, "-C", work], check=True)
        compiler = work / "toolchain"
    else:
        compiler = None
        if (CACHE / ARCHIVE).exists():
            check_file(CACHE / ARCHIVE, ARCHIVE_HASH)
    if compiler:
        for name in ("pi32v2/bin/clang", "pi32v2/bin/ld", "common/bin/objcopy", "common/bin/objdump"):
            if not os.access(compiler / name, os.X_OK):
                raise SystemExit(f"Missing executable: {compiler / name}")
    return compiler, sdk


def prepare_radio(source):
    # Link only the hardware drivers and SBC decoder into the synth. There is
    # no router application build, boot request or executable payload.
    root = source / "router"
    subprocess.run(["git", "init", "--quiet", root], check=True)
    subprocess.run(["git", "fetch", "--quiet", "--depth=1", "--no-tags",
                    ROUTER_URL, ROUTER_REV], cwd=root, check=True)
    subprocess.run(["git", "checkout", "--quiet", "--detach", ROUTER_REV], cwd=root, check=True)
    # Retain the RC1 record magic, ownership checks and interrupted-write
    # protection. No app sources, linker scripts or launch code are applied.
    subprocess.run(["git", "apply", "--include=src/device/storage.c",
                    FIRMWARE / "patches/advanced.patch"], cwd=root, check=True)
    subprocess.run(["git", "apply", FIRMWARE / "patches/hub.patch"], cwd=root, check=True)
    subprocess.run([sys.executable, FIRMWARE / "tools/mdma_bt_vectors.py", root], check=True)
    shutil.copyfile(root / "src/bsp/chip/ble_rf_tables_v15.h",
                    source / "firmware/gen/ble_rf_tables.h")


def provenance(compiler, sdk, expected, actual, version, source):
    """Bind the report to observed inputs; do not capture secrets or paths."""
    def git_text(*command, cwd=FIRMWARE.parent):
        result = subprocess.run(["git", *command], cwd=cwd, capture_output=True, text=True)
        return result.stdout.strip() if result.returncode == 0 else None

    status = git_text("status", "--porcelain")
    return {
        "source_commit": git_text("rev-parse", "HEAD"),
        "source_dirty": None if status is None else bool(status),
        "dinghy_commit": git_text("rev-parse", "HEAD", cwd=source),
        "router_commit": git_text("rev-parse", "HEAD", cwd=source / "router"),
        "lwip_commit": git_text("rev-parse", "HEAD", cwd=source / "lwip"),
        "toolchain": {
            "source": "supplied" if os.getenv("JIELI_TOOLCHAIN") else "managed",
            "managed_archive": TOOLCHAIN,
            "managed_archive_expected_sha256": ARCHIVE_HASH,
            "executables_sha256": {
                name: sha256(compiler / name) for name in (
                    "pi32v2/bin/clang", "pi32v2/bin/ld",
                    "common/bin/objcopy", "common/bin/objdump")
            },
        },
        "sdk": {"source": "supplied" if os.getenv("AC79_SDK") else "managed",
                "managed_revision": SDK_REV,
                "files_sha256": {name: sha256(sdk / SDK_PATH / name) for name in SDK_FILES}},
        "board": "fm1", "model": "pro", "version": version,
        "extra_defines_sha256": hashlib.sha256(os.getenv("DINGHY_DEFS", "").encode()).hexdigest(),
        "expected_sha256": expected,
        "matches_active_manifest": actual == expected,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=["doctor", "build", "test", "verify", "emulator"])
    stage = parser.add_mutually_exclusive_group()
    stage.add_argument("--stage-release", help="Build a numbered release before recording its digest")
    stage.add_argument("--candidate", help="Stage a new x.y.z-rcN build without altering either manifest")
    args = parser.parse_args()
    mode = args.mode
    expected, version = release()
    if args.candidate is not None:
        if mode != "build" or not re.fullmatch(r"\d+\.\d+\.\d+-rc[1-9]\d*", args.candidate):
            parser.error("--candidate requires build and a version such as 0.8.5-rc1")
        version = args.candidate
    if args.stage_release is not None:
        if mode != "build" or not re.fullmatch(r"\d\.\d\.\d(?:-final)?", args.stage_release):
            parser.error("--stage-release requires build and a version such as 0.9.8 or 0.9.8-final")
        version = args.stage_release
    check_tools(mode)
    if mode == "doctor":
        with tempfile.TemporaryDirectory() as temp:
            # Test the linker and runtime, including the sanitizers used in run-all.sh.
            probe = Path(temp) / "probe"
            subprocess.run(["cc", "-x", "c", "-", "-fsanitize=address,undefined",
                            "-o", probe], input=b"int main(void){return 0;}", check=True)
            subprocess.run([probe], check=True)
        compiler, sdk = dependencies(None)
        print(f"MDMA {version} · {platform.system()} {platform.machine()} · local tools found")
        print(f"Compiler: {compiler or CACHE / ARCHIVE}")
        print(f"SDK: {sdk}")
        print("Missing managed files will download on build. Run make verify to check the result.")
        return

    with tempfile.TemporaryDirectory(prefix="mdma-") as tmp:
        work = Path(tmp).resolve()
        source = work / "dinghy"
        if mode != "test":
            compiler, sdk = dependencies(work)
        subprocess.run([FIRMWARE / "prepare-dinghy.sh", source], check=True)
        tests = [FIRMWARE / "tests/run-all.sh"]
        if mode != "test":
            prepare_radio(source)
            subprocess.run([sys.executable, FIRMWARE / "hub/prepare.py", source], check=True)
            env = dict(os.environ, JIELI_TOOLCHAIN=str(compiler), AC79_SDK=str(sdk),
                       PYTHON=sys.executable, BOARD="fm1", MODEL="pro",
                       DINGHY_DEFS=os.environ.get("DINGHY_DEFS", "") + " -Werror=implicit-function-declaration")
            subprocess.run(["./build.sh", "--release", version], cwd=source, env=env, check=True)
            package = source / "build" / f"mdma-{version}.fwsc"
            actual = digest(package)
            memory = measure(compiler, source / "build")
            # Archive the exact linked artifacts and their checksums, even
            # for a diagnostic build whose image fails the release comparison.
            symbols = archive(OUT, source / "build", package, actual, memory,
                              provenance(compiler, sdk, expected, actual, version, source))
            print(f"Build evidence: {symbols}", flush=True)
            if mode in ("verify", "emulator") and actual != expected:
                raise SystemExit(f"Release mismatch. Expected {expected}, built {actual}.")
        if mode != "build":
            OUT.mkdir(exist_ok=True)
            log = OUT / "host.log"
            with log.open("w") as stream:
                result = subprocess.run(tests, cwd=source, stdout=stream, stderr=subprocess.STDOUT)
            if result.returncode:
                print("\n".join(log.read_text(errors="replace").splitlines()[-15:])[-1800:])
                raise SystemExit(f"Host tests failed. See {log}")
            print(f"Host tests passed · {log}", flush=True)
        if mode == "emulator":
            subprocess.run([sys.executable, FIRMWARE / "tests/run.py", "bench",
                            "--image", package], check=True)
        if mode != "test":
            OUT.mkdir(exist_ok=True)
            with tempfile.TemporaryDirectory(dir=OUT) as stage:
                staged = Path(stage) / package.name
                shutil.copyfile(package, staged)
                sums = staged.parent / "SHA256SUMS"
                sums.write_text(f"{actual}  {package.name}\n")
                report = staged.parent / "memory.json"
                report.write_text(json.dumps(dict(sha256=actual, **memory), indent=2) + "\n")
                for item in (staged, sums, report):
                    item.replace(OUT / item.name)
            print(f"{actual}  {OUT / package.name}")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        raise SystemExit(str(error))
