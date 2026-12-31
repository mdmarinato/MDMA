#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Prepare a fresh packed diagnostic INPUT, not a native-radio
release or firmware to install. Uses the project's pinned dependency path.
No radio/TLS entrypoints enabled; keep source/objects for test_link_budget."""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
sys.path.insert(0, str(ROOT / "firmware"))
import build  # existing repo's pinned preparation and hash verification
from pack_native_font import pack_font

FLAGS = "-DMDMA_PACKED_MELODY_LAB=1 -DMDMA_PACKED_GROOVE_LAB=1 -DMDMA_PACKED_SPLASH_LAB=1 -Werror=implicit-function-declaration"


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("output", type=Path)
    p.add_argument("--pack-mix", action="store_true", help="also losslessly pack compressor table")
    p.add_argument("--pack-font", action="store_true", help="also losslessly pack pinned binary small font in prepared tree")
    p.add_argument("--pack-lead", action="store_true", help="also losslessly pack lead filter coefficient identity")
    p.add_argument("--display-only", action="store_true", help="pack display assets only; leave audio pattern and DSP tables original")
    p.add_argument("--allow-dirty", action="store_true", help="diagnostic only; records dirty provenance")
    a = p.parse_args()
    if a.display_only and (a.pack_mix or a.pack_lead):
        p.error("--display-only cannot also pack DSP tables")
    def git(*args):
        return subprocess.check_output(["git","-C",str(ROOT),*args],text=True).strip()
    dirty=bool(git("status","--porcelain"))
    if dirty and not a.allow_dirty:raise SystemExit("Source tree dirty; do not silently attribute a build to HEAD")
    work=a.output.resolve()
    work.mkdir(parents=False,exist_ok=False)
    source=work/"dinghy"
    expected,version=build.release()
    build.check_tools("build")
    compiler,sdk=build.dependencies(work)
    subprocess.run([str(build.FIRMWARE/"prepare-dinghy.sh"),str(source)],check=True)
    build.prepare_radio(source)
    subprocess.run([sys.executable,str(build.FIRMWARE/"hub/prepare.py"),str(source)],check=True)
    font_pack=pack_font(source) if a.pack_font else None
    flags=("-DMDMA_PACKED_SPLASH_LAB=1 -Werror=implicit-function-declaration" if a.display_only else FLAGS)
    flags+=(" -DMDMA_PACKED_MIX_LAB=1" if a.pack_mix else "")+(" -DMDMA_PACKED_LEAD_LAB=1" if a.pack_lead else "")
    env=dict(os.environ,JIELI_TOOLCHAIN=str(compiler),AC79_SDK=str(sdk),PYTHON=sys.executable,
             BOARD="fm1",MODEL="pro",DINGHY_DEFS=flags)
    subprocess.run(["./build.sh","--release",version],cwd=source,env=env,check=True)
    output=source/"build";elf=output/"dinghy.elf";package=output/f"mdma-{version}.fwsc"
    # Discard packaging immediately; only prepared objects/maps are
    # required and retained. Even a failed later validation can't leave a
    # device-update package in the diagnostic folder.
    package_sha=build.digest(package)
    package.unlink()
    memory=build.measure(compiler,output)
    symbols=subprocess.check_output([str(compiler/"common/bin/objdump"),"-t",str(elf)],text=True)
    names=("boot_ink_packed","boot_title_packed","boot_band_packed","boot_credit_packed","boot_motto_packed")
    if a.display_only:
        names+=("melody_patterns","groove_patterns","lead_lowpass","mix_comp0","mix_comp1","mix_comp2")
        for name in ("melody_packed_patterns","groove_packed_drums","groove_packed_basses",
                     "lead_lowpass_packed","mix_comp0_packed","mix_comp1_packed","mix_comp2_packed"):
            assert not re.search(r"\s"+name+r"$",symbols,re.M),name
    else:
        names+=("melody_packed_patterns","groove_packed_drums","groove_packed_basses")
    if a.pack_mix:
        names+=("mix_comp0_packed","mix_comp1_packed","mix_comp2_packed")
        for k in range(3):assert not re.search(r"\smix_comp"+str(k)+r"$",symbols,re.M)
    if a.pack_lead:
        names+=("lead_lowpass_packed","lead_lowpass_correction")
        assert not re.search(r"\slead_lowpass$",symbols,re.M)
    if a.pack_font:
        names+=("FONT_S_PACKED_DATA",)
        assert not re.search(r"\sFONT_S_DATA$",symbols,re.M)
    for name in names:
        assert re.search(r"\s"+name+r"$",symbols,re.M),name
    for name in ("native_session","mdma_native_lab_begin","boot_ink","boot_title","boot_band","boot_credit","boot_motto"):
        assert not re.search(r"\s"+name+r"$",symbols,re.M),name
    report={"purpose":"noninstallable diagnostic baseline input","flags":flags,
            "font_pack":font_pack,"display_only":a.display_only,
            "source_tree":git("rev-parse","HEAD^{tree}"),"source_dirty":dirty,"memory":memory,
            "object_sha256":build.digest(output/"dinghy.o"),"elf_sha256":build.digest(elf),
            "package_sha256_discarded":package_sha,
            "provenance":build.provenance(compiler,sdk,expected,package_sha,version,source)}
    # No distributable firmware package is kept. The exact diagnostic
    # linker consumes only prepared objects and the stock baseline map.
    (work/"baseline.json").write_text(json.dumps(report,indent=2)+"\n")
    print("Prepared packed noninstallable baseline; use test_link_budget.sh with pinned BearSSL.")


if __name__=="__main__":main()
