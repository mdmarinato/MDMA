#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import copy
import json
from pathlib import Path
import tempfile
from link_evidence import SCHEMA,LIMITS,PROFILES,BOOL_FLAGS,validate,write_report,link_input_digest

def fixture():
    sha="a"*64;git="b"*40
    return {"schema":SCHEMA,"purpose":"link-only diagnostic; never install",
        "hardware_qualified":False,"public_origin_verified":False,"ci_verified":False,
        "image_artifacts_retained":False,
        "source":{"head":git,"tree":git,"dirty":True,"link_script_sha256":sha,"evidence_tool_sha256":sha},
        "pins":{k:git for k in ("dinghy","router","lwip","bearssl")},
        "toolchain":{k:sha for k in ("clang_sha256","linker_sha256")},
        "baseline":{"elf_sha256":sha,"object_sha256":sha,"map_sha256":sha,"preparation_manifest_sha256":None,
                    "source_tree":None,"flags":None,"packed_font":False},
        "overlay_sha256":{"firmware/src/example.c":sha},
        "fixture_root_objects":{"narrow_sha256":sha,"broad_sha256":sha},
        "flags":dict({k:False for k in BOOL_FLAGS},synth_chunk=6),
        "limits":LIMITS.copy(),
        "profiles":{k:{"link_ok":True,"elf_sha256":sha,"map_sha256":sha,
                       "memory":dict(LIMITS),"object_count":4,"link_inputs_sha256":sha} for k in PROFILES}}

def reject(mutator):
    r=fixture();mutator(r)
    try:validate(r)
    except (ValueError,KeyError,TypeError):return
    raise AssertionError("accepted malformed evidence")

def main():
    r=fixture();validate(r)
    for flag in ("hardware_qualified","public_origin_verified","ci_verified","image_artifacts_retained"):
        reject(lambda x:x.__setitem__(flag,True))
    reject(lambda x:x["profiles"].pop("broad"))
    reject(lambda x:x["profiles"]["broad"]["memory"].__setitem__("application",999999))
    reject(lambda x:x["profiles"]["broad"].__setitem__("elf_sha256",None))
    reject(lambda x:x["flags"].__setitem__("synth_chunk",4))
    reject(lambda x:x["flags"].__setitem__("ingest_bytes",16384))
    reject(lambda x:x["flags"].__setitem__("pcm_frames",16384))
    reject(lambda x:x["flags"].__setitem__("chain_rx",True))
    reject(lambda x:x["flags"].__setitem__("chain_rx","yes"))
    reject(lambda x:x["flags"].__setitem__("early_arp",True))
    reject(lambda x:x["flags"].__setitem__("early_arp","yes"))
    reject(lambda x:x["flags"].__setitem__("native_visual",True))
    reject(lambda x:x["flags"].update(native_only=True,native_visual=True))
    reject(lambda x:x["flags"].__setitem__("native_visual","yes"))
    qualified=copy.deepcopy(r);qualified["flags"].update(native_only=True,chain_rx=True,early_arp=True,ui=True,native_visual=True);validate(qualified)
    reject(lambda x:x["flags"].update(native_only=True,full_record=True,ingest_bytes=16384,pcm_frames=16384))
    reject(lambda x:x["source"].__setitem__("dirty","false"))
    reject(lambda x:x["overlay_sha256"].__setitem__("../secret","a"*64))
    reject(lambda x:x["toolchain"].clear())
    reject(lambda x:x["baseline"].__setitem__("map_sha256","bad"))
    reject(lambda x:x["profiles"]["radio"].__setitem__("object_count",0))
    fail=copy.deepcopy(r);p=fail["profiles"]["broad"];p["link_ok"]=False;p["elf_sha256"]=None;p["memory"]["application"]+=1
    validate(fail)
    with tempfile.TemporaryDirectory() as d:
        a,b=Path(d)/"a.o",Path(d)/"b.o";a.write_bytes(b"A");b.write_bytes(b"B")
        ordered=link_input_digest([a,b]);assert ordered!=link_input_digest([b,a])
        b.write_bytes(b"C");assert ordered!=link_input_digest([a,b])
        target=Path(d)/"evidence.json";write_report(target,r)
        original=target.read_bytes();assert json.loads(original)==r
        try:write_report(target,fail)
        except FileExistsError:pass
        else:raise AssertionError("overwrote existing evidence")
        assert target.read_bytes()==original
    print("Evidence validation: 23 malformed/overclaim cases refused, overflow explicit, no overwrite")

if __name__=="__main__":main()
