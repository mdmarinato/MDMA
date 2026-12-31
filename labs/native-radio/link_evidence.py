#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Link-only native-radio evidence: hashes and budgets, never qualification.

No ELF, binary, key, generated certificate or package is copied out of the
disposable build directory. Fixture anchors may vary on each run; the
specific linked outputs and inputs are hashed, not claimed reproducible
byte-for-byte across distinct ephemeral trust roots.
"""
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys

SCHEMA="mdma-native-link-evidence-v1"
LIMITS={"application":581564,"data_bss":98304,"pool":344064}
PROFILES=("radio","narrow","broad")
BOOL_FLAGS=("ui","full_record","aa48","isolated","rng_probe","rx_probe")

def digest(path):
    h=hashlib.sha256()
    with Path(path).open("rb") as f:
        for block in iter(lambda:f.read(1024*1024),b""):
            h.update(block)
    return h.hexdigest()

def link_input_digest(objects):
    """Hash actual ordered linker file inputs without exposing local paths."""
    h=hashlib.sha256()
    for path in map(Path,objects):
        h.update(path.name.encode("utf-8")+b"\0"+digest(path).encode("ascii")+b"\n")
    return h.hexdigest()

def git(path,*args):
    return subprocess.check_output(["git","-C",str(path),*args],text=True).strip()

def header(root,prepared,tc,bear,fixture_small,fixture_broad,flags):
    root,prepared,tc,bear=map(Path,(root,prepared,tc,bear))
    base_report=prepared.parent/"baseline.json"
    base=json.loads(base_report.read_text()) if base_report.is_file() else {}
    # Hash actual copied/compiled inputs, including patched driver and
    # untrusted fixture-anchor objects, but never export their contents.
    overlay={}
    for p in sorted(Path("budget-probe").iterdir()):
        if p.suffix in (".c",".h",".inc",".S"):
            overlay[str(p)]=digest(p)
    for name in ("mdma_network_driver.c","mdma_hub.h","mdma_native_station_driver.h",
                 "mdma_network_listen.h","mdma_native_pcm_diag.h","mdma_native_ui.h",
                 "mdma_panel.c","mdma_network.h","mdma_advanced_lcd.h",
                 "mdma_radio_meter.h","mdma_sample_lcd.h","mdma_sample_panel.h",
                 "mdma_access.h","mdma_visual_signal.h","mdma_native_audio_diag.h","gfx.c","dinghy.c"):
        p=Path("firmware/src")/name
        if p.is_file():overlay[str(p)]=digest(p)
    for p in (Path("firmware/gen/felucca_font.h"),Path("firmware/app.ld"),
              Path("router/src/device/wifi_own.c"),Path("hub/hub.c")):
        overlay[str(p)]=digest(p)
    return {
        "schema":SCHEMA,"purpose":"link-only diagnostic; never install",
        "hardware_qualified":False,"public_origin_verified":False,"ci_verified":False,
        "image_artifacts_retained":False,
        "source":{"head":git(root,"rev-parse","HEAD"),"tree":git(root,"rev-parse","HEAD^{tree}"),
                  "dirty":bool(git(root,"status","--porcelain")),
                  "link_script_sha256":digest(root/"labs/native-radio/test_link_budget.sh"),
                  "evidence_tool_sha256":digest(root/"labs/native-radio/link_evidence.py")},
        "pins":{"dinghy":git(prepared,"rev-parse","HEAD"),
                "router":git(prepared/"router","rev-parse","HEAD"),
                "lwip":git(prepared/"lwip","rev-parse","HEAD"),
                "bearssl":git(bear,"rev-parse","HEAD")},
        "toolchain":{"clang_sha256":digest(tc/"pi32v2/bin/clang"),
                     "linker_sha256":digest(tc/"pi32v2/bin/ld")},
        "baseline":{"elf_sha256":digest(prepared/"build/dinghy.elf"),
                    "object_sha256":digest(prepared/"build/dinghy.o"),
                    "map_sha256":digest(prepared/"build/mdma.map"),
                    "preparation_manifest_sha256":digest(base_report) if base_report.is_file() else None,
                    "source_tree":base.get("source_tree"),"flags":base.get("flags"),
                    "packed_font":base.get("font_pack") is not None,
                    "display_only":bool(base.get("display_only",False))},
        "overlay_sha256":overlay,
        "fixture_root_objects":{"narrow_sha256":digest(fixture_small),"broad_sha256":digest(fixture_broad)},
        "flags":flags,"limits":LIMITS.copy(),"profiles":{}
    }

def validate(report):
    def require(ok,message):
        if not ok:raise ValueError(message)
    def hexsha(v,n=64):
        return isinstance(v,str) and re.fullmatch(r"[0-9a-f]{"+str(n)+r"}",v)
    require(report.get("schema")==SCHEMA,"schema")
    for k in ("hardware_qualified","public_origin_verified","ci_verified","image_artifacts_retained"):
        require(report.get(k) is False,k)
    require(report.get("limits")==LIMITS,"limits")
    flags=report["flags"]
    require(all(type(flags.get(k)) is bool for k in BOOL_FLAGS),"flags")
    require(type(flags.get("native_only",False)) is bool,"native-only flag")
    require(type(flags.get("chain_rx",False)) is bool and (not flags.get("chain_rx",False) or flags.get("native_only",False)),"chain RX flag requires native-only")
    require(type(flags.get("early_arp",False)) is bool and (not flags.get("early_arp",False) or flags.get("native_only",False)),"early ARP flag requires native-only")
    require(type(flags.get("native_visual",False)) is bool and (not flags.get("native_visual",False) or (flags.get("native_only",False) and flags["ui"])),"USB VS flag requires native-only UI")
    default_ingest=4096 if flags["full_record"] else 8192
    ingest=flags.get("ingest_bytes",default_ingest)
    require(type(ingest) is int and ingest in (4096,8192,16384),"compressed FIFO capacity")
    require(ingest==default_ingest or (flags.get("native_only",False) and flags["full_record"]),"larger FIFO requires native-only full-record mode")
    pcm=flags.get("pcm_frames",12288)
    require(type(pcm) is int and pcm in (12288,14336,16384),"PCM capacity")
    require(pcm==12288 or(flags.get("native_only",False) and flags["full_record"]),"wider PCM requires native-only full record")
    require(not(pcm==16384 and ingest==16384),"combined ring budget")
    require(flags.get("synth_chunk") in (2,6) and not(flags["rng_probe"] and flags["rx_probe"]),"profile flags")
    source=report["source"]
    require(hexsha(source["head"],40) and hexsha(source["tree"],40) and
            type(source["dirty"]) is bool and hexsha(source["link_script_sha256"]) and
            hexsha(source["evidence_tool_sha256"]),"source")
    pins=report["pins"]
    require(set(pins)=={"dinghy","router","lwip","bearssl"} and all(hexsha(x,40) for x in pins.values()),"pins")
    for section,keys in (("toolchain",{"clang_sha256","linker_sha256"}),
                         ("fixture_root_objects",{"narrow_sha256","broad_sha256"})):
        require(set(report[section])==keys and all(hexsha(v) for v in report[section].values()),section)
    base=report["baseline"]
    require(all(hexsha(base[k]) for k in ("elf_sha256","object_sha256","map_sha256")),"baseline hashes")
    require(base["preparation_manifest_sha256"] is None or hexsha(base["preparation_manifest_sha256"]),"baseline manifest")
    require(base["source_tree"] is None or hexsha(base["source_tree"],40),"baseline source tree")
    require(base["flags"] is None or isinstance(base["flags"],str),"baseline flags")
    require(type(base["packed_font"]) is bool and type(base.get("display_only",False)) is bool,"baseline pack flags")
    overlay=report["overlay_sha256"]
    require(bool(overlay) and all(isinstance(k,str) and not Path(k).is_absolute() and
            ".." not in Path(k).parts and hexsha(v) for k,v in overlay.items()),"overlays")
    require(set(report["profiles"])==set(PROFILES),"profile set")
    for name,p in report["profiles"].items():
        require(type(p["link_ok"]) is bool and hexsha(p["map_sha256"]),"profile status/map")
        require(type(p["object_count"]) is int and p["object_count"]>0 and
                hexsha(p["link_inputs_sha256"]),"ordered link inputs")
        require(set(p["memory"])==set(LIMITS) and all(type(v) is int and v>=0 for v in p["memory"].values()),"memory")
        if p["link_ok"]:
            require(hexsha(p["elf_sha256"]) and all(p["memory"][k]<=v for k,v in LIMITS.items()),"successful link budget")
        else:
            require(p["elf_sha256"] is None and p["memory"]["application"]>LIMITS["application"],"failed link must remain unqualified")
    return report

def write_report(path,report):
    validate(report)
    with Path(path).open("x",encoding="utf-8") as f:
        json.dump(report,f,indent=2,sort_keys=True)
        f.write("\n")

if __name__=="__main__":
    try:
        p=Path(sys.argv[1])
        if p.stat().st_size>262144:raise ValueError("oversized evidence")
        validate(json.loads(p.read_text()))
        print("Link-only evidence structurally valid; hardware, origin and CI remain unqualified.")
    except (OSError,ValueError,KeyError,TypeError,IndexError) as e:
        print("Evidence rejected:",e,file=sys.stderr)
        raise SystemExit(1)
