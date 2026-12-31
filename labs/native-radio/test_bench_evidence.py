#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import copy,json,pathlib,subprocess,sys,tempfile
from bench_evidence import template,check,digest,GATES,METRICS
here=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as tmp:
    root=pathlib.Path(tmp)
    # Fabricated schema fixture only; never an actual measurement or
    # physical report delivered to user.
    report=root/"pending.json"
    subprocess.run([sys.executable,str(here/"bench_evidence.py"),"init",str(report)],check=True)
    orig=report.read_bytes()
    assert subprocess.run([sys.executable,str(here/"bench_evidence.py"),"init",str(report)],capture_output=True).returncode!=0
    assert report.read_bytes()==orig
    bad,_=check(json.loads(orig),root);assert len(bad)>len(GATES)
    evidence=root/"synthetic.txt";evidence.write_text("Schema test only. No hardware.")
    d=template();d["mode"]="synthetic";d["source_commit"]="a"*40;d["candidate_sha256"]="b"*64;d["profile"]="broad-full"
    d["gates"]={g:{"status":"pass","evidence":"synthetic.txt","sha256":digest(evidence)} for g in GATES}
    d["metrics"]=dict.fromkeys(METRICS,0)|{"duration_ms":30000,"audio_blocks":5167,"pcm_accepted":1323000,"pcm_played":1323000,
        "global_max_ticks":100000,"deadline_ticks":139264,"user_untouched_bytes":3000,"supervisor_untouched_bytes":1000,"native_poll_max_ticks":70000}
    bad,notes=check(d,root);assert len(bad)==1 and "not a physical" in bad[0]
    # Unit tests validate schema failures while keeping synthetic mode.
    for key,value,needle in [("audio_overruns",1,"overrun"),("native_underruns",1,"underflow"),("audio_blocks",1,"blocks"),
        ("pcm_played",1,"lost"),("global_max_ticks",139265,"deadline"),("user_untouched_bytes",0,"stack"),("native_poll_max_ticks",0,"poll")]:
        x=copy.deepcopy(d);x["metrics"][key]=value
        bad,_=check(x,root);assert any(needle in issue for issue in bad)
    x=copy.deepcopy(d);x["gates"][GATES[0]]["evidence"]="../escape";assert any("outside" in issue for issue in check(x,root)[0])
    evidence.write_text("modified")
    assert sum("hash mismatch" in issue for issue in check(d,root)[0])==len(GATES)
    print("pending/synthetic templates remain NOT QUALIFIED; 7 metrics, path and hash failure gates exercised")
