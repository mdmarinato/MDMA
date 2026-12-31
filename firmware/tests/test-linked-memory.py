# SPDX-License-Identifier: GPL-3.0-only
"""Unit checks for the link-time melody storage guard."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from memory_report import melody_flash, groove_flash

table = "melody_patterns"
row = "melody_row_0"
sizes = {table: 17024, row: 16}
sections = {table: ".text", row: ".text"}
assert melody_flash(sizes, sections) == {
    "rows": 1, "rows_bytes": 16, "pointer_table_bytes": 17024,
}
for sized, placed in (
    (sizes, {**sections, table: ".pool"}),
    (sizes, {**sections, row: ".bss"}),
    ({**sizes, row: 15}, sections),
    ({**sizes, table: 17028}, sections),
    ({table: 17024}, {table: ".text"}),
):
    try:
        melody_flash(sized, placed)
    except ValueError:
        pass
    else:
        raise AssertionError("invalid melody layout accepted")
print("Melody XIP layout guard: valid and five invalid layouts checked.")
packed_sizes={"melody_packed_rows":11712,"melody_packed_patterns":5472}
packed_sections={k:".text" for k in packed_sizes}
assert melody_flash(packed_sizes,packed_sections)=={"rows":732,"rows_bytes":11712,"index_table_bytes":5472}
for sized,placed in (
    ({**packed_sizes,"melody_packed_rows":11711},packed_sections),
    ({**packed_sizes,"melody_packed_rows":16400},packed_sections),
    ({**packed_sizes,"melody_packed_patterns":5473},packed_sections),
    (packed_sizes,{**packed_sections,"melody_packed_rows":".pool"}),
    ({**packed_sizes,"melody_patterns":17024},{**packed_sections,"melody_patterns":".text"}),
):
    try:
        melody_flash(sized,placed)
    except ValueError:
        pass
    else:
        raise AssertionError("invalid packed melody layout accepted")
print("Packed melody XIP layout guard: valid and five invalid layouts checked.")

groove_sizes = {"groove_packed_patterns": 1216, "groove_packed_drums": 5376, "groove_packed_basses": 1360}
groove_sections = {k: ".text" for k in groove_sizes}
assert groove_flash({}, {}) is None
assert groove_flash(groove_sizes, groove_sections) == {
    "drum_rows": 448, "bass_rows": 68, "drum_bytes": 5376, "bass_bytes": 1360, "index_table_bytes": 1216,
}
for sized, placed in (
    ({**groove_sizes, "groove_packed_patterns": 1218}, groove_sections),
    ({**groove_sizes, "groove_packed_drums": 6156}, groove_sections),
    ({**groove_sizes, "groove_packed_basses": 1361}, groove_sections),
    (groove_sizes, {**groove_sections, "groove_packed_basses": ".pool"}),
    (groove_sizes, {**groove_sections, "groove_patterns": ".text"}),
):
    try:
        groove_flash(sized, placed)
    except ValueError:
        pass
    else:
        raise AssertionError("invalid packed groove layout accepted")
print("Packed groove XIP layout guard: valid and five invalid layouts checked.")


from memory_report import check_buffers, check_native_symbols

layout = [
    ("cv_px", ".pool", 38400), ("clip_store", ".loop_audio", 20480),
    ("clip_second", ".pool", 20480), ("samples", ".pool", 49152),
    ("btr_pcm", ".pool", 32768), ("abuf", ".bss", 4096),
    ("mdma_usb_ring", ".bss", 4096), ("ua_ring", ".bss", 2048),
]
addresses = {}
sizes = {}
sections = {}
at = 0
for name, section, size in layout:
    addresses[name] = at
    sizes[name] = size
    sections[name] = section
    at += size
check_buffers(addresses, sizes, sections)
for addr, size, sect in (
    ({k: v for k, v in addresses.items() if k != "samples"}, sizes, sections),
    ({**addresses, "clip_second": addresses["clip_store"] + 1}, sizes, sections),
    (addresses, {**sizes, "ua_ring": 1}, sections),
    (addresses, sizes, {**sections, "cv_px": ".bss"}),
):
    try:
        check_buffers(addr, size, sect)
    except ValueError:
        pass
    else:
        raise AssertionError("invalid buffer layout accepted")

required = ("isr_bti_bt", "isr_bti_slot", "mdma_bt_mix", "mdma_network_mix",
            "hub_open", "hub_input", "mdma_network_idle", "mdma_radio_power_ready")
addresses = {name: 0 for name in required}
sizes = {}
for i, name in enumerate(("wifi_rxb", "wifi_txb", "mdma_usb_dma")):
    addresses[name] = 0x01C08000 + i * 1024
    sizes[name] = 1024
check_native_symbols(addresses, sizes)
for addr, size in (
    ({k: v for k, v in addresses.items() if k != "hub_input"}, sizes),
    ({k: v for k, v in addresses.items() if k != "wifi_rxb"}, sizes),
    (addresses, {**sizes, "wifi_txb": 0}),
    ({**addresses, "mdma_usb_dma": 0x01C20000}, sizes),
    ({**addresses, "router_image": 0}, sizes),
):
    try:
        check_native_symbols(addr, size)
    except ValueError:
        pass
    else:
        raise AssertionError("invalid native symbols accepted")
print("Static buffers and native radio guards: valid and nine invalid layouts checked.")
