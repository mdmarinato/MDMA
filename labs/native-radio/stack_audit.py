#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Audit the exact pi32v2 narrow diagnostic's visible entry allocations.
This is explicitly a partial static path subtotal, not whole-stack WCET or
proof of remaining capacity (other callers, jumps, callbacks, IRQs, dynamic/
later adjustments, alignment, ABI and indirect TLS work aren't modeled)."""
import re
import sys

PATHS = (
    ("mdma_network_service", "mdma_native_service", "nss_poll",
     "mp3dec_decode_frame", "L3_imdct36", "L3_dct3_9"),
    ("mdma_network_service", "mdma_native_service", "nss_poll",
     "mp3dec_decode_frame", "mp3d_synth_pair"),
    ("mdma_network_service", "mdma_native_service", "nss_poll",
     "br_ssl_engine_recvrec_ack"),
)


def push_bytes(registers):
    words = set()
    for r in registers.strip("{}").split(","):
        r = r.strip()
        if re.fullmatch(r"r\d+-r\d+", r):
            a, b = map(int, re.findall(r"\d+", r))
            assert 0 <= b <= a < 16, r
            part = {"r"+str(x) for x in range(b, a+1)}
        else:
            assert re.fullmatch(r"rets|r(?:[0-9]|1[0-5])", r), r
            part = {r}
        assert not words & part, registers
        words |= part
    return 4*len(words)


def allocation(insns):
    total = 0
    for op in insns:
        push = re.fullmatch(r"\[--sp\] = (.+)", op)
        adjust = re.fullmatch(r"sp \+= -(\d+)", op)
        if push:
            total += push_bytes(push[1])
        elif adjust:
            total += int(adjust[1])
        else:
            # Only the contiguous entry prologue. Do not interpret later
            # stack changes or claim there are none.
            break
    return total


def audit(symbols, disassembly):
    funcs = {}
    absolutes = {}
    for line in symbols.splitlines():
        m = re.match(r"^([0-9a-f]+)\s+\w\s+F\s+\.\S+\s+([0-9a-f]+)\s+(\S+)$", line)
        if m:
            funcs[m[3]] = (int(m[1],16), int(m[2],16))
        m = re.match(r"^([0-9a-f]+)\s+\*ABS\*\s+[0-9a-f]+\s+(_[us]stack_(?:lo|top))$", line)
        if m:
            absolutes[m[2]] = int(m[1],16)
    ustack = absolutes["_ustack_top"]-absolutes["_ustack_lo"]
    sstack = absolutes["_sstack_top"]-absolutes["_sstack_lo"]
    print(f"Actual linked reservations: user {ustack} B, supervisor {sstack} B (not combined)")
    insns = {}
    for line in disassembly.splitlines():
        m = re.match(r"^\s*([0-9a-f]+):\s+(?:[0-9a-f]{2}\s+)+(.+)$", line)
        if m:
            # objdump may show pseudo parallel instructions with spacing.
            insns[int(m[1],16)] = m[2].strip()
    # Exact startup machine code: the inserted loop starts after CLI and
    # saved old SSP, ends before new SP/SSP and first C call. Check targets
    # against linked absolute reservations, not a hard-coded board address.
    boot = re.search(r"^_start:\n(.*?)\n\n",disassembly,re.M|re.S)[1]
    ops = [x.split("\t",1)[1].strip() for x in boot.splitlines() if "\t" in x]
    mark = next(i for i,x in enumerate(ops) if x.startswith("r3 = 2774181210"))
    assert ops.index("cli")<mark and ops[mark-1]=="[r3+48] = r1"
    for j, stack in ((1,"u"),(7,"s")):
        assert ops[mark+j].startswith(f"r1 = {absolutes['_'+stack+'stack_lo']}")
        assert ops[mark+j+1].startswith(f"r2 = {absolutes['_'+stack+'stack_top']}")
        assert ops[mark+j+2:mark+j+5]==["r4 = r1 ^ r3","[r1+0] = r4","r1 = r1 + 4"]
        assert ops[mark+j+5].startswith("if (r1 < r2) goto ")
    assert ops[mark+13].startswith("sp = ") and ops[mark+14].startswith("ssp = ") and "<fm1_cstart :" in ops[mark+15]
    print("Exact diagnostic startup: two address-mixed paint loops inside linked ranges, before SP/SSP/C call; guards unchanged, no runtime execution.")
    # Shared start control may cause compiler to outline formerly inlined
    # provider/session functions. Resolve only the expected direct layers
    # by concrete calls; fail if missing rather than pretend old path.
    def body(name):
        start,size=funcs[name]
        return [insns[a] for a in range(start,start+size,2) if a in insns]
    def targets(name):
        return {int(m[1],16) for op in body(name)
                if (m:=re.search(r"^call .+<[^>]+ : ([0-9a-f]+) >$",op))}
    def start_path(root):
        dest="br_ssl_client_reset"
        allowed=[n for n in funcs if n==dest or n in ("nsa_start","nsp_begin","nss_begin","radio_tls_begin")]
        queue=[(root,)]
        while queue:
            path=queue.pop(0)
            if path[-1]==dest:return path
            for n in allowed:
                if n not in path and funcs[n][0] in targets(path[-1]):queue.append(path+(n,))
        raise AssertionError(("No actual start call path to TLS reset",root,allowed))
    start_roots=["mdma_native_lab_begin"]
    if "mdma_native_ui_select" in funcs:start_roots.append("mdma_native_ui_select")
    for path in PATHS+tuple(start_path(r) for r in start_roots):
        total = 0
        frames = []
        for i, name in enumerate(path):
            start, size = funcs[name]
            assert size and start in insns, name
            body = [insns[a] for a in range(start,start+size,2) if a in insns]
            frame = allocation(body)
            frames.append(f"{name}={frame}")
            if i+1 < len(path):
                next_addr = funcs[path[i+1]][0]
                calls = [re.search(r"^call .+<[^>]+ : ([0-9a-f]+) >$", op) for op in body]
                assert any(m and int(m[1],16)==next_addr for m in calls), (name,path[i+1])
            total += frame
        print("Known direct-call entry subtotal:", " + ".join(frames), f"= {total} B; reservation minus subtotal {ustack-total} B (NOT free stack)")
        assert total < ustack, path
    print("Not modeled: upstream frames, dynamic/later stack adjustment, indirect/TLS VM callbacks, IRQ/supervisor stack, actual path feasibility; physical watermark still mandatory.")


if __name__=="__main__":
    assert push_bytes("{rets, r15-r4}")==52
    assert allocation(["[--sp] = rets", "sp += -532", "r0 = sp + 0"])==536
    assert allocation(["[--sp] = {rets, r15-r4}","sp += -4096","sp += -4096","sp += -4096","sp += -580","r1 = r0"])==12920
    assert allocation(["r0 = r1","sp += -8"])==0
    if len(sys.argv)!=3:
        raise SystemExit("usage: stack_audit.py symbols disassembly")
    with open(sys.argv[1]) as f, open(sys.argv[2]) as d:
        audit(f.read(),d.read())
