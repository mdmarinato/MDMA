#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Exact diagnostic ELF link (not a firmware build for installation).
# TLS variants root the actual opt-in station driver and qualified start.
# Usage: TOOLCHAIN PREPARED_PACKED_DINGHY PINNED_BEARSSL
# PREPARED_PACKED_DINGHY must be a completed packed-only diagnostic
# build with the normal pinned build.sh, 1.2.9, no radio/TLS roots.
set -eu
test "$#" = 3
# This is a native-radio diagnostic, not an RF-coexistence build.
if [ "${MDMA_BLE_INTEROP_LAB:-0}" = 1 ] || [ "${MDMA_VISUAL_MIDI_LAB:-0}" = 1 ]; then
    echo "Use independent BLE/VS profile; direct BLE/VS flags are not propagated by native link" >&2; exit 2
fi
case "${DINGHY_DEFS:-}" in
    *MDMA_BLE_INTEROP_LAB*|*MDMA_VISUAL_MIDI_LAB*)
        echo "Native link ignores DINGHY_DEFS; use explicit native profile controls" >&2; exit 2;;
esac
if [ "${MDMA_NATIVE_VISUAL_MIDI_LAB:-0}" = 1 ] &&
   { [ "${MDMA_NATIVE_ONLY_LAB:-0}" != 1 ] || [ "${MDMA_NATIVE_UI_LAB:-0}" != 1 ]; }; then
    echo "Native USB VS link requires native-only UI" >&2; exit 2
fi
tc=$(CDPATH= cd -- "$1" && pwd)
prepared=$(CDPATH= cd -- "$2" && pwd)
bear=$(CDPATH= cd -- "$3" && pwd)
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
root=$(CDPATH= cd -- "$here/../.." && pwd)
report_path=
if [ -n "${MDMA_NATIVE_LINK_REPORT:-}" ]; then
    report_path=$(python3 -c 'import os,sys;print(os.path.abspath(sys.argv[1]))' "$MDMA_NATIVE_LINK_REPORT")
    if [ -e "$report_path" ] || [ -L "$report_path" ]; then
        echo "Refuse existing link evidence destination" >&2
        exit 2
    fi
fi
test "$(git -C "$prepared" rev-parse HEAD)" = ea1b6bf5973b11f9b4b806d08155602aaa0b505e
test "$(git -C "$prepared/router" rev-parse HEAD)" = db71f370aa3b327e298b818855ba952dd3b9948f
test "$(git -C "$prepared/lwip" rev-parse HEAD)" = 77dcd25a72509eb83f72b033d219b1d40cd8eb95
test "$(git -C "$bear" rev-parse HEAD)" = 8ef7680081c61b486622f2d983c0d3d21e83caad
test -z "$(git -C "$bear" status --porcelain)"
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
# Verify stock packed symbol layout before any rooting; don't reuse a
# radio-enabled image as baseline. Copy prepared objects and source.
"$tc/common/bin/objdump" -t "$prepared/build/dinghy.elf" >"$tmp/packed.symbols"
patternflags=
if grep -q 'melody_packed_patterns$' "$tmp/packed.symbols"; then
    grep -q 'groove_packed_drums$' "$tmp/packed.symbols"
    patternflags="-DMDMA_PACKED_MELODY_LAB=1 -DMDMA_PACKED_GROOVE_LAB=1"
else
    # Display-only baseline intentionally retains original audio tables.
    test "${MDMA_NATIVE_ONLY_LAB:-0}" = 1
    for sym in melody_patterns groove_patterns lead_lowpass mix_comp0 mix_comp1 mix_comp2; do
        grep -q " $sym$" "$tmp/packed.symbols"
    done
    for sym in melody_packed_patterns groove_packed_drums lead_lowpass_packed mix_comp0_packed; do
        if grep -q " $sym$" "$tmp/packed.symbols"; then
            echo "Unexpected packed audio symbol $sym in display-only baseline" >&2; exit 2
        fi
    done
    echo "Display-only packed baseline, original audio tables"
fi
if grep -q 'lab_tls_pump\|radio_pipeline\|native_session\|mdma_native_lab_begin' "$tmp/packed.symbols"; then
    echo "Refuse native-enabled input as baseline" >&2; exit 2
fi
if grep -Eq ' (mdma_ble_realtime|mdma_ble_tx_ready|le_tx_ready|visual_signal)$' "$tmp/packed.symbols"; then
    echo "Refuse BLE-interop/VS-enabled prepared baseline; only packed stock baseline is supported" >&2; exit 2
fi
# For the optional triple-packed baseline, verify all five exact art data
# symbols in XIP and no duplicate original table. Dual/mono remain valid.
if grep -q 'boot_ink_packed$' "$tmp/packed.symbols"; then
    for layer in ink title band credit motto; do
        grep -Eq "\.text[[:space:]]+[0-9a-f]+[[:space:]]+boot_${layer}_packed$" "$tmp/packed.symbols"
        if grep -q "boot_${layer}$" "$tmp/packed.symbols"; then
            echo "Unexpected raw splash symbol" >&2; exit 2
        fi
    done
fi
cp -a "$prepared" "$tmp/dinghy"
cd "$tmp/dinghy"
mkdir -p budget-probe
# Use pinned startup only. Paint exact stack reservations before first C
# call, with interrupts already disabled; only disposable native image.
python3 - "$here/stack_boot.inc" <<'PYBOOT'
import pathlib,sys
p=pathlib.Path("firmware/crt0.S")
src=p.read_text()
point="\tsp = _ustack_top"
assert src.count(point)==1 and src.index("\tcli")<src.index(point)<src.index("\tcall fm1_cstart")
assert src.index("[r3 + 0x30] = r1")<src.index(point)
pathlib.Path("budget-probe/crt0-native.S").write_text(src.replace(point,pathlib.Path(sys.argv[1]).read_text()+point))
PYBOOT
"$tc/pi32v2/bin/clang" -target pi32v2 -c budget-probe/crt0-native.S -o budget-probe/crt0-native.o
python3 "$here/gen_station_presets.py" --check
cp "$here/station_presets.inc" budget-probe/
cp "$here/"*.h "$here/target_probe.c" "$here/tls_target_probe.c" "$here/link_budget_roots.c" budget-probe/
# Always start from repo's original driver; harmonize declarations ONLY
# in this disposable unity (target size_t is a different 32-bit type).
cp "$root/firmware/src/mdma_network_driver.c" firmware/src/mdma_network_driver.c
cp "$root/firmware/src/mdma_hub.h" firmware/src/mdma_hub.h
cp "$root/firmware/src/mdma_native_station_driver.h" firmware/src/mdma_native_station_driver.h
cp "$root/firmware/src/mdma_network_listen.h" firmware/src/mdma_network_listen.h
cp "$root/firmware/src/mdma_native_pcm_diag.h" firmware/src/mdma_native_pcm_diag.h
cp "$root/firmware/src/mdma_native_ui.h" firmware/src/mdma_native_ui.h
benchflags=
if [ "${MDMA_NATIVE_ISOLATED_BENCH:-0}" = 1 ]; then
    benchflags=-DMDMA_NATIVE_ISOLATED_BENCH=1
    echo "Isolated native bench catalog: one reserved fixture only"
fi
onlyflags=
if [ "${MDMA_NATIVE_ONLY_LAB:-0}" = 1 ]; then
    test "${MDMA_NATIVE_UI_LAB:-0}" = 1
    onlyflags=-DMDMA_NATIVE_ONLY_LAB=1
    echo "Native-only lab: browser listener/page/clients omitted"
fi
chainflags=
if [ "${MDMA_NATIVE_CHAIN_RX_LAB:-0}" = 1 ]; then
    test "${MDMA_NATIVE_ONLY_LAB:-0}" = 1
    chainflags=-DMDMA_NATIVE_CHAIN_RX_LAB=1
    echo "Native-only optional bounded ciphertext chain append"
fi
earlyarpflags=
if [ "${MDMA_NATIVE_EARLY_ARP_LAB:-0}" = 1 ]; then
    test "${MDMA_NATIVE_ONLY_LAB:-0}" = 1
    earlyarpflags=-DMDMA_NATIVE_EARLY_ARP_LAB=1
    echo "Native-only early next-hop refresh"
fi
visualflags=
if [ "${MDMA_NATIVE_VISUAL_MIDI_LAB:-0}" = 1 ]; then
    test "${MDMA_NATIVE_ONLY_LAB:-0}" = 1
    test "${MDMA_NATIVE_UI_LAB:-0}" = 1
    visualflags=-DMDMA_VISUAL_MIDI_LAB=1
    echo "Optional native-only USB VS telemetry (link only; no BLE interop)"
fi
ui_object=
if [ "${MDMA_NATIVE_UI_LAB:-0}" = 1 ]; then
    grep -q 'boot_ink_packed$' "$tmp/packed.symbols"
    mixflags=
    if grep -q 'mix_comp0_packed$' "$tmp/packed.symbols"; then mixflags=-DMDMA_PACKED_MIX_LAB=1; fi
    leadflags=
    if grep -q 'lead_lowpass_packed$' "$tmp/packed.symbols"; then leadflags=-DMDMA_PACKED_LEAD_LAB=1; fi
    for file in mdma_panel.c mdma_network.h mdma_advanced_lcd.h mdma_radio_meter.h mdma_sample_lcd.h mdma_sample_panel.h mdma_access.h mdma_visual_signal.h mdma_native_audio_diag.h; do
        cp "$root/firmware/src/$file" "firmware/src/$file"
    done
    "$tc/pi32v2/bin/clang" -target pi32v2 -Os -ffunction-sections -fno-builtin -Wall -Wno-unused-function \
        -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -DFELUCCA_ID='"FM-1_63770001"' -DAPP_VER='"1.2.9"' \
        $patternflags -DMDMA_PACKED_SPLASH_LAB=1 $mixflags $leadflags \
        -DMDMA_RADIO=1 -DMDMA_BT_TX=1 -DMDMA_NETWORK=1 -DMDMA_NATIVE_UI_LAB=1 $benchflags $onlyflags $visualflags -Werror=implicit-function-declaration \
        -c firmware/src/dinghy.c -o budget-probe/dinghy-native-ui.o
    ui_object=budget-probe/dinghy-native-ui.o
fi
git -C router show HEAD:src/device/wifi_own.c >router/src/device/wifi_own.c
git -C router apply "$root/firmware/patches/hub.patch"
cp "$root/firmware/hub/hub.c" hub/hub.c
sed -i '/#include <stdint.h>/a #include <stddef.h>' firmware/src/mdma_network_driver.c
sed -i 's/void \*memcpy(void \*,const void \*,unsigned);/void *memcpy(void *,const void *,size_t);/;s/void \*memset(void \*,int,unsigned);/void *memset(void *,int,size_t);/;s/int memcmp(const void \*,const void \*,unsigned);/int memcmp(const void *,const void *,size_t);/' firmware/src/mdma_network_driver.c
printf '\n#ifndef MDMA_NATIVE_STATION_LAB\n#include "link_budget_roots.c"\n#endif\n' >>firmware/src/mdma_network_driver.c
# Compiler-rt archive shipped with pinned toolchain is used for local
# measurement only; review its exact notices before any distribution.
"$tc/pi32v2/bin/clang" -target pi32v2 -Os -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -c "$here/link_budget_libc.c" -o budget-probe/libc.o
# Root eight independently generated synthetic P-256 anchors in narrow
# diagnostic to measure actual linked table budget, never as production trust.
"$here/test_trust_bundle.sh" "$bear" "$tc" "$tmp/fixture-ca.o" "$tmp/fixture-broad-ca.o"
mkdir "$tmp/bear-obj"
export src="$bear" out="$tmp/bear-obj" TC="$tc/pi32v2/bin/clang" mdma="$root"
(cd "$bear";find src -name '*.c' -print0 | xargs -0 -P4 -I{} sh -c '
f=$1; dest=$out/$(echo "$f" | tr / _).o
"$TC" -target pi32v2 -Os -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -DBR_USE_UNIX_TIME=0 -DBR_USE_URANDOM=0 -DBR_USE_WIN32_TIME=0 -DBR_USE_WIN32_RAND=0 -DBR_RDRAND=0 -DBR_64=0 -Werror=implicit-function-declaration -I "$mdma/firmware/hub/freestanding" -I "$src/inc" -I "$src/src" -c "$f" -o "$dest"
' sh {})
# Native-owner Hub translation unit compiled only for TLS diagnostic.
cp "$root/firmware/hub/hub.c" hub/hub.c
"$TC" -target pi32v2 -Ihub -Ihub/freestanding -Ilwip/src/include -fdata-sections -Os -ffunction-sections -fno-builtin \
    -Wall -Wno-unused-function -DMDMA_NETWORK=1 -DMDMA_NATIVE_TCP_LAB=1 $onlyflags -Werror=implicit-function-declaration \
    -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -c hub/hub.c -o budget-probe/hub-native.o
synth_chunk=${MDMA_NATIVE_SYNTH_CHUNK:-6}
case "$synth_chunk" in 2|6) ;; *) echo "Unsupported target synthesis chunk" >&2; exit 2;; esac
echo "Native synthesis chunk: $synth_chunk bands"
recordflags=
ingestflags=
ingest_bytes=8192
if [ "${MDMA_NATIVE_FULL_RECORD_LAB:-0}" = 1 ]; then
    recordflags=-DMDMA_NATIVE_FULL_RECORD_LAB=1
    ingest_bytes=4096
    echo "Full standard TLS record diagnostic"
fi
if [ -n "${MDMA_NATIVE_INGEST_CAP:-}" ]; then
    test "${MDMA_NATIVE_ONLY_LAB:-0}" = 1
    test "${MDMA_NATIVE_FULL_RECORD_LAB:-0}" = 1
    case "$MDMA_NATIVE_INGEST_CAP" in 4096|8192|16384) ;; *) exit 2;; esac
    ingest_bytes=$MDMA_NATIVE_INGEST_CAP
    ingestflags="-DMDMA_NATIVE_INGEST_CAP=$ingest_bytes"
fi
echo "Compressed FIFO: $ingest_bytes bytes"
pcmflags=
pcm_frames=12288
if [ -n "${MDMA_NATIVE_PCM_FRAMES:-}" ]; then
    test "${MDMA_NATIVE_ONLY_LAB:-0}" = 1
    test "${MDMA_NATIVE_FULL_RECORD_LAB:-0}" = 1
    case "$MDMA_NATIVE_PCM_FRAMES" in 12288|14336|16384) ;; *) exit 2;; esac
    if [ "$MDMA_NATIVE_PCM_FRAMES" = 16384 ] && [ "$ingest_bytes" = 16384 ]; then
        echo "Largest combined rings exceed lab pool budget" >&2; exit 2
    fi
    pcm_frames=$MDMA_NATIVE_PCM_FRAMES
    pcmflags="-DMDMA_NATIVE_PCM_FRAMES=$pcm_frames"
fi
echo "PCM ring: $pcm_frames stereo frames (4096 native initial prime unchanged)"
aaflags=
if [ "${MDMA_NATIVE_AA_LAB:-0}" = 1 ]; then
    aaflags=-DMDMA_NATIVE_AA_LAB=1
    echo "Optional 48 kHz anti-alias candidate (unqualified physical timing)"
fi
rngflags=
if [ "${MDMA_NATIVE_RNG_BENCH:-0}" = 1 ]; then rngflags=-DMDMA_NATIVE_RNG_BENCH=1; fi
rxflags=
if [ "${MDMA_NATIVE_RX_BENCH:-0}" = 1 ]; then rxflags=-DMDMA_NATIVE_RX_BENCH=1; fi
test -z "$rngflags" || test -z "$rxflags"
for profile in radio narrow broad; do
  flags=
  case "$profile" in
    narrow) flags="-DMDMA_NATIVE_STATION_LAB=1 -DMDMA_NATIVE_STACK_LAB=1 -DMDMA_NATIVE_TCP_LAB=1 -DMDMA_TLS_P256_ONLY";;
    broad) flags="-DMDMA_NATIVE_STATION_LAB=1 -DMDMA_NATIVE_STACK_LAB=1 -DMDMA_NATIVE_TCP_LAB=1";;
  esac
  if [ "$profile" != radio ]; then flags="$flags $recordflags $rngflags $rxflags $aaflags $benchflags $onlyflags $ingestflags $pcmflags $chainflags $earlyarpflags"; fi
  "$TC" -target pi32v2 -Irouter/src/bsp/chip -Irouter/src/include -Irouter/src/device -Irouter/src/wifi -Ihub -Ihub/freestanding -Ilwip/src/include -Ibudget-probe -I"$bear/inc" -fdata-sections \
      -Os -ffunction-sections -fno-builtin -Wall -Wno-unused-function $patternflags -DMDMA_NATIVE_RADIO_LAB=1 \
      -DMINIMP3_RADIO_SYNTH_CHUNK="$synth_chunk" -DMINIMP3_RADIO_FRAME_LIMIT=1441 -DMINIMP3_RADIO_EXACT_FRAME=1 $flags \
      -DMDMA_RADIO=1 -DMDMA_BT_TX=1 -DMDMA_NETWORK=1 -DFELUCCA_ID='"FM-1_63770001"' -DAPP_VER='"1.2.9"' \
      -Werror=implicit-function-declaration -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -c firmware/src/mdma_network_driver.c -o "budget-probe/network-$profile.o"
done
python3 - "$tc" "$tmp/bear-obj" "$here/stack_audit.py" "$tmp/fixture-ca.o" "$tmp/fixture-broad-ca.o" "$ui_object" "$rngflags" "$rxflags" "$root" "$prepared" "$report_path" "$recordflags" "$synth_chunk" "$aaflags" "$benchflags" "$bear" "$onlyflags" "$ingest_bytes" "$pcm_frames" "$chainflags" "$earlyarpflags" "$visualflags" <<'PY'
import pathlib,re,subprocess,sys
tc=pathlib.Path(sys.argv[1]);bear=pathlib.Path(sys.argv[2]);b=pathlib.Path("build");p=pathlib.Path("budget-probe")
evidence=None
if sys.argv[11]:
    root=pathlib.Path(sys.argv[9])
    sys.path.insert(0,str(root/"labs/native-radio"))
    from link_evidence import header,digest,link_input_digest,write_report
    flags={"ui":bool(sys.argv[6]),"rng_probe":bool(sys.argv[7]),"rx_probe":bool(sys.argv[8]),
           "full_record":bool(sys.argv[12]),"synth_chunk":int(sys.argv[13]),
           "aa48":bool(sys.argv[14]),"isolated":bool(sys.argv[15]),"native_only":bool(sys.argv[17]),"ingest_bytes":int(sys.argv[18]),"pcm_frames":int(sys.argv[19]),"chain_rx":bool(sys.argv[20]),"early_arp":bool(sys.argv[21]),"native_visual":bool(sys.argv[22])}
    evidence=header(root,sys.argv[10],tc,sys.argv[16],
                    sys.argv[4],sys.argv[5],flags)

common="lab_pcm_begin lab_pcm_write lab_pcm_stop".split()
plain="probe_step probe_begin probe_start probe_query probe_dns probe_link probe_bind probe_arp probe_dns_send probe_dns_rx probe_tcp_send probe_tcp_rx".split()
tls="mdma_native_lab_begin mdma_native_lab_clock mdma_native_lab_clock_utc mdma_native_lab_entropy mdma_native_lab_status mdma_native_lab_error mdma_native_lab_pcm_report mdma_native_lab_provision_error mdma_native_lab_epoch mdma_native_lab_report mdma_native_lab_stack mdma_native_lab_select mdma_native_lab_label mdma_native_lab_stop mdma_lab_fixture_ca mdma_native_lab_arm mdma_native_ui_ready mdma_native_ui_select mdma_native_ui_running mdma_native_ui_capture_ready mdma_native_ui_phase mdma_native_ui_reason mdma_native_ui_choice_at mdma_native_ui_current mdma_native_ui_retry_on mdma_native_ui_retry_pending mdma_native_ui_retry_toggle mdma_native_ui_stop".split()
if sys.argv[7]:
    tls+=["mdma_native_lab_rng_begin","mdma_native_lab_rng_cancel","mdma_native_lab_rng_report"]
if sys.argv[6]:
    tls+=["mdma_native_lab_audio_report"]
if sys.argv[8]:
    tls+=["mdma_native_lab_rx_begin","mdma_native_lab_rx_cancel","mdma_native_lab_rx_report"]
def report(name,path):
    s={}
    for m in re.finditer(r'^\.(text|ram_text|loop_audio|data|bss|pool)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)(?: load address 0x([0-9a-f]+))?',path.read_text(),re.M):
        s[m[1]]=(int(m[2],16),int(m[3],16),int(m[4],16) if m[4] else None)
    app=s["data"][2]+s["data"][1]-s["text"][0]
    ram=s["bss"][0]+s["bss"][1]-s["data"][0]
    ramloop=s["loop_audio"][0]+s["loop_audio"][1]-s["ram_text"][0]
    assert 0<=ramloop<=24576,"RAM code/loop budget"
    print(name,"application",app,"margin",581564-app,"RAM code/loop",ramloop,"margin",24576-ramloop,"data+BSS",ram,"margin",98304-ram,"pool",s["pool"][1],"margin",344064-s["pool"][1])
    return {"application":app,"data_bss":ram,"pool":s["pool"][1]}
report("packed-only",b/"mdma.map")
baseline_symbols=subprocess.check_output([str(tc/"common/bin/objdump"),"-t",str(b/"dinghy.elf")],text=True)
font_packed=bool(re.search(r"\sFONT_S_PACKED_DATA$",baseline_symbols,re.M))
lead_packed=bool(re.search(r"\slead_lowpass_packed$",baseline_symbols,re.M))
display_only=not bool(re.search(r"\smelody_packed_patterns$",baseline_symbols,re.M))
for profile in ("radio","narrow","broad"):
    objs=[b/x for x in ("fm1_vec.o","fm1_isr.o")]
    objs.append(pathlib.Path(sys.argv[6]) if profile!="radio" and sys.argv[6] else b/"dinghy.o")
    objs.insert(0,b/"crt0.o" if profile=="radio" else p/"crt0-native.o")
    objs += [p/f"network-{profile}.o",b/"mdma_bluetooth.o",b/"mdma_bluetooth_tx.o"]
    objs += [b/(x.stem+".o") for x in sorted(pathlib.Path("router/src/bt/br/sbc_dec").glob("*.c"))]
    objs += [b/"hub.o" if profile=="radio" else p/"hub-native.o"]+[b/(x.split("/")[-1]+".o") for x in "timeouts init def mem memp netif pbuf stats sys tcp tcp_in tcp_out inet_chksum ip ipv4/ip4 ipv4/ip4_addr".split()]
    if profile!="radio":objs+=sorted(bear.glob("*.o"))+[pathlib.Path(sys.argv[4 if profile=="narrow" else 5])]
    objs += [p/"libc.o",tc/"pi32v2/lib/libcompiler-rt.a"]
    names=tls if profile!="radio" else common+plain
    args=[str(tc/"pi32v2/bin/ld"),"--gc-sections","-e","_start","-T","firmware/app.ld"]+[x for r in names for x in ("-u",r)]+[str(o) for o in objs]+["-Map",str(p/f"{profile}.map"),"-o",str(p/f"{profile}.elf")]
    r=subprocess.run(args,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
    print(profile,"link status",r.returncode,r.stdout.strip())
    memory=report(profile,p/f"{profile}.map")
    app=memory["application"]
    if evidence is not None:
        evidence["profiles"][profile]={"link_ok":not bool(r.returncode),"memory":memory,
            "map_sha256":digest(p/f"{profile}.map"),
            "object_count":len(objs),"link_inputs_sha256":link_input_digest(objs),
            "elf_sha256":None if r.returncode else digest(p/f"{profile}.elf")}
    if r.returncode:
        assert "region `XIP' overflowed" in r.stdout and app>581564,r.stdout
    else:
        assert app<=581564
        if profile!="radio":
            symbols=subprocess.check_output([str(tc/"common/bin/objdump"),"-t",str(p/f"{profile}.elf")],text=True)
            assert not re.search(r"\s(?:mdma_ble_realtime|mdma_ble_tx_ready|le_tx_ready)$",symbols,re.M)
            have_visual=bool(re.search(r"\.bss\s+[0-9a-f]+\s+visual_signal$",symbols,re.M))
            assert have_visual==bool(sys.argv[22]),"native USB VS symbol qualification"
            if sys.argv[17]:
                for name in ("page_response","clients","picture","listener","accepted"):
                    assert not re.search(r"\s"+name+r"$",symbols,re.M),name
            if font_packed:
                assert re.search(r"\sFONT_S_PACKED_DATA$",symbols,re.M)
                assert not re.search(r"\sFONT_S_DATA$",symbols,re.M)
            if lead_packed:
                assert re.search(r"\slead_lowpass_packed$",symbols,re.M)
                assert re.search(r"\slead_lowpass_correction$",symbols,re.M)
                assert not re.search(r"\slead_lowpass$",symbols,re.M)
            if display_only:
                for name in ("melody_patterns","groove_patterns","lead_lowpass","mix_comp0","mix_comp1","mix_comp2"):
                    assert re.search(r"\s"+name+r"$",symbols,re.M),name
                for name in ("melody_packed_patterns","groove_packed_drums","lead_lowpass_packed","mix_comp0_packed"):
                    assert not re.search(r"\s"+name+r"$",symbols,re.M),name
            assert re.search(r"\.pool\s+[0-9a-f]+\s+native_session$",symbols,re.M)
            for name in ("mdma_native_lab_begin","mdma_native_lab_clock","mdma_native_lab_clock_utc","mdma_native_lab_entropy","mdma_native_lab_status","mdma_native_lab_error","mdma_native_lab_pcm_report","mdma_native_lab_provision_error","mdma_native_lab_epoch","mdma_native_lab_report","mdma_native_lab_stack","mdma_native_lab_select","mdma_native_lab_label","mdma_native_lab_stop","mdma_lab_fixture_ca","mdma_native_lab_arm","mdma_native_ui_ready","mdma_native_ui_select","mdma_native_ui_running","mdma_native_ui_capture_ready","mdma_native_ui_phase","mdma_native_ui_reason","mdma_native_ui_choice_at","mdma_native_ui_current","mdma_network_idle","mdma_network_service"):
                assert re.search(r"\s"+name+r"$",symbols,re.M),name
            assert not re.search(r"\s(?:probe_start|lab_station_begin)$",symbols,re.M)
            print("Actual driver root and pool confirmed; no plaintext diagnostic root")
            if profile=="narrow":
                sym=p/"narrow.symbols";dis=p/"narrow.disassembly"
                sym.write_text(symbols)
                dis.write_text(subprocess.check_output([str(tc/"common/bin/objdump"),"-d",str(p/f"{profile}.elf")],text=True))
                subprocess.run([sys.executable,sys.argv[3],str(sym),str(dis)],check=True)
if evidence is not None:
    write_report(sys.argv[11],evidence)
    print("Link-only evidence manifest written; no installable artifact or qualification.")
PY
