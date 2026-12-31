#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check evidence completeness, NEVER grant physical trust, arm, flash or
approve a release. A fully populated report remains for human review.
No IDs, secrets, samples, root keys or network credentials required."""
import argparse
import hashlib
import json
from pathlib import Path
import re

GATES = (
    "usb_data_recovery", "backup_and_install_authorization", "candidate_identity",
    "qualified_utc", "qualified_entropy", "qualified_rx_integrity_replay",
    "ca_provenance", "isolated_tls_peer", "mono_playback", "stereo320_playback",
    "local_controls_retune_stop", "capture_ownership", "coexistence",
    "stack_observation", "audio_timing", "stock_restore",
)
METRICS = (
    "duration_ms","audio_blocks","audio_overruns","native_underruns",
    "pcm_accepted","pcm_played","pcm_discarded","global_max_ticks","deadline_ticks",
    "user_untouched_bytes","supervisor_untouched_bytes","native_poll_max_ticks",
    "polls_over_period",
)
SHA = re.compile(r"[0-9a-f]{64}")
COMMIT = re.compile(r"[0-9a-f]{40}")


def template():
    return {"schema":1,"mode":"pending","source_commit":None,"candidate_sha256":None,
            "profile":None,"gates":{g:{"status":"pending","evidence":None,"sha256":None} for g in GATES},
            "metrics":{m:None for m in METRICS}}


def digest(path):
    h=hashlib.sha256()
    with path.open("rb") as f:
        for part in iter(lambda:f.read(65536),b""):h.update(part)
    return h.hexdigest()


def check(data, folder):
    bad=[];notes=[]
    if data.get("schema")!=1:bad.append("schema mismatch")
    if data.get("mode")!="physical":bad.append("not a physical report; synthetic/pending cannot qualify")
    if not COMMIT.fullmatch(str(data.get("source_commit"))):bad.append("missing exact source commit")
    if not SHA.fullmatch(str(data.get("candidate_sha256"))):bad.append("missing exact candidate SHA-256")
    if data.get("profile") not in ("narrow-small","narrow-full","broad-small","broad-full"):bad.append("missing exact TLS profile")
    gates=data.get("gates")
    if not isinstance(gates,dict) or set(gates)!=set(GATES):
        bad.append("missing/unrecognized mandatory gate names");gates={}
    for name in GATES:
        item=gates.get(name)
        if not isinstance(item,dict) or item.get("status")!="pass":
            bad.append(f"{name}: no reviewed pass");continue
        rel=item.get("evidence");expected=item.get("sha256")
        if not isinstance(rel,str) or not rel or not SHA.fullmatch(str(expected)):
            bad.append(f"{name}: no hashed local evidence");continue
        p=(folder/rel).resolve()
        if Path(rel).is_absolute() or not p.is_relative_to(folder) or not p.is_file():
            bad.append(f"{name}: evidence outside report folder or missing");continue
        if p.stat().st_size==0 or p.stat().st_size>100_000_000:
            bad.append(f"{name}: empty or oversized evidence");continue
        if digest(p)!=expected:bad.append(f"{name}: evidence hash mismatch")
    m=data.get("metrics")
    if not isinstance(m,dict) or set(m)!=set(METRICS) or any(type(m[x]) is not int or not 0<=m[x]<=0xffffffff for x in METRICS):
        bad.append("missing physical numeric metrics")
    else:
        if not 30_000<=m["duration_ms"]<86_400_000:bad.append("physical measured window <30s or ambiguous duration")
        if m["audio_blocks"]<m["duration_ms"]*170//1000:bad.append("fewer than 170 completed audio blocks per second")
        if m["audio_overruns"] or m["native_underruns"]:bad.append("audio overrun or native underflow observed")
        if not 0<m["pcm_played"]==m["pcm_accepted"] or m["pcm_discarded"]:bad.append("finite acceptance run lost/discarded PCM")
        if m["deadline_ticks"]!=256*544 or not 0<m["global_max_ticks"]<=m["deadline_ticks"]:
            bad.append("invalid/exceeded stock ISR deadline high water")
        if not 0<m["user_untouched_bytes"]<=24320 or not 0<m["supervisor_untouched_bytes"]<=7936 or m["user_untouched_bytes"]%4 or m["supervisor_untouched_bytes"]%4:
            bad.append("stack paint observation absent/outside reservations")
        if not m["native_poll_max_ticks"]:bad.append("no measured native poll duration")
        if m["polls_over_period"]:notes.append("native poll above 4ms observed; examine handshake versus streaming samples")
        if m["user_untouched_bytes"]<2048 or m["supervisor_untouched_bytes"]<512:
            notes.append("tight observed stack margin; paint is not peak proof, review before any release")
    return bad,notes


def main():
    p=argparse.ArgumentParser(description=__doc__)
    sub=p.add_subparsers(dest="action",required=True)
    for name in ("init","check"):sub.add_parser(name).add_argument("report",type=Path)
    args=p.parse_args()
    if args.action=="init":
        with args.report.open("x") as f:json.dump(template(),f,indent=2);f.write("\n")
        print("Created pending evidence template; no physical result entered.")
        return
    report=args.report.resolve()
    data=json.loads(report.read_text())
    if not isinstance(data,dict):raise SystemExit("Expected object report")
    bad,notes=check(data,report.parent)
    for issue in bad:print("MISSING/FAIL:",issue)
    for note in notes:print("REVIEW:",note)
    print("NOT QUALIFIED" if bad else "EVIDENCE COMPLETE FOR HUMAN REVIEW; NOT AUTHORIZATION OR CERTIFICATION")
    raise SystemExit(bool(bad))


if __name__=="__main__":main()
