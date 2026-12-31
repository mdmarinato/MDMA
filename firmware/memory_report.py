# SPDX-License-Identifier: GPL-3.0-only
"""Measure the linked image. Report static allocation, never runtime stack depth."""

import subprocess


def check_buffers(addresses, sizes, sections):
    """Check the static working sets used concurrently by the panel and audio."""
    layout = {
        "cv_px": (".pool", 240 * 80 * 2),
        "clip_store": (".loop_audio", 20480),
        "clip_second": (".pool", 20480),
        "samples": (".pool", 12288 * 4),
        "btr_pcm": (".pool", 8192 * 4),
        "abuf": (".bss", 4096),
        "mdma_usb_ring": (".bss", 4096),
        "ua_ring": (".bss", 2048),
    }
    ranges = []
    for name, (section, size) in layout.items():
        if name not in addresses or sections.get(name) != section or sizes.get(name) != size:
            raise ValueError(f"Expected {name} in {section} with {size} bytes")
        start = addresses[name]
        ranges.append((start, start + size, name))
    ranges.sort()
    for current, following in zip(ranges, ranges[1:]):
        if current[1] > following[0]:
            raise ValueError(f"Overlapping buffers {current[2]} and {following[2]}")


def melody_flash(sizes, sections):
    """The runtime uses only seven pointers per pattern, never a RAM expansion."""
    if "melody_packed_patterns" in sections:
        rows_size=sizes.get("melody_packed_rows",0)
        index_size=19 * 4 * 8 * 9
        if ("melody_patterns" in sections or any(k.startswith("melody_row_") for k in sections)
                or sections.get("melody_packed_rows") != ".text" or not rows_size or rows_size % 16
                or rows_size//16 > 1024 or sections["melody_packed_patterns"] != ".text"
                or sizes["melody_packed_patterns"] != index_size):
            raise ValueError("Expected packed melody index and rows in XIP flash")
        return {"rows":rows_size//16,"rows_bytes":rows_size,"index_table_bytes":index_size}
    rows = sorted(name for name in sections if name.startswith("melody_row_"))
    if not rows or any(sections[name] != ".text" or sizes[name] != 16 for name in rows):
        raise ValueError("Expected deduplicated 16-byte melody rows in XIP flash")
    pointers = 19 * 4 * 8 * 7 * 4
    if sections.get("melody_patterns") != ".text" or sizes.get("melody_patterns") != pointers:
        raise ValueError("Expected the compact melody pointer table in XIP flash")
    return {"rows": len(rows), "rows_bytes": 16 * len(rows), "pointer_table_bytes": pointers}


def groove_flash(sizes, sections):
    """Validate opt-in independent drum/bass XIP rows, without a RAM copy."""
    cols = ("groove_packed_patterns", "groove_packed_drums", "groove_packed_basses")
    if not any(k in sections for k in cols):
        return None
    index, drums, basses = (sizes.get(k, 0) for k in cols)
    if ("groove_patterns" in sections or any(sections.get(k) != ".text" for k in cols)
            or index != 19 * 4 * 8 * 2 or not drums or drums % 12 or drums // 12 > 512
            or not basses or basses % 20 or basses // 20 > 128):
        raise ValueError("Expected packed groove index and independent rows in XIP flash")
    return {"drum_rows": drums // 12, "bass_rows": basses // 20,
            "drum_bytes": drums, "bass_bytes": basses, "index_table_bytes": index}


def check_native_symbols(addresses, sizes):
    # Catch a host-only stub or a discarded radio interrupt handler before
    # promoting the package. Both mixers must be reachable in this same ELF.
    required = {"isr_bti_bt", "isr_bti_slot", "mdma_bt_mix", "mdma_network_mix", "hub_open", "hub_input", "mdma_network_idle", "mdma_radio_power_ready"}
    if not required.issubset(addresses):
        raise ValueError(f"Missing native radio symbols: {sorted(required - addresses.keys())}")
    for name in ("wifi_rxb", "wifi_txb", "mdma_usb_dma"):
        if name not in addresses or name not in sizes:
            raise ValueError(f"Missing DMA symbol: {name}")
        if not (0x01C08000 <= addresses[name] < addresses[name] + sizes[name] <= 0x01C20000):
            raise ValueError(f"{name} is outside low SRAM")
    if {"mdma_request", "router_image", "wifi_image"}.intersection(addresses):
        raise ValueError("Found a legacy application switch or embedded executable")


def measure(compiler, build):
    table = subprocess.check_output(
        [compiler / "common/bin/objdump", "-t", build / "dinghy.elf"], text=True)
    addresses, sizes, sections = {}, {}, {}
    for line in table.splitlines():
        fields = line.split()
        if len(fields) >= 4 and fields[-3] in (".text", ".data", ".bss", ".pool", ".ram_text", ".loop_audio", "*ABS*"):
            sections[fields[-1]] = fields[-3]
            addresses[fields[-1]] = int(fields[0], 16)
            sizes[fields[-1]] = int(fields[-2], 16)

    check_buffers(addresses, sizes, sections)
    melody = melody_flash(sizes, sections)
    groove = groove_flash(sizes, sections)
    check_native_symbols(addresses, sizes)

    def span(end, start):
        return addresses["_" + end] - addresses["_" + start]

    limits = {}
    for line in (build / "mdma.map").read_text().splitlines():
        fields = line.split()
        if len(fields) == 4 and fields[0] in ("XIP", "RAMTEXT", "RAM", "POOL"):
            limits[fields[0]] = int(fields[2], 16)
    regions = {
        "Application": ((build / "dinghy.bin").stat().st_size, limits["XIP"]),
        "RAM code and Loop buffer": (span("loop_end", "rt_start"), limits["RAMTEXT"]),
        "Data and BSS": (span("bss_end", "data_start"), limits["RAM"]),
        "Pool": (span("pool_end", "pool_start"), limits["POOL"]),
    }
    for name, (used, capacity) in regions.items():
        if not 0 < used <= capacity:
            raise ValueError(f"{name} exceeds budget or is missing")
        print(f"{name:<16} {used:>7} / {capacity:>7} B  {100 * (1 - used / capacity):.1f}% available")
    groups = {
        "LCD canvas": ["cv_px"],
        "Delay and room": ["delay_line", "room_lines", "fdn_line", "delivery.ring"],
        "Audio buffers": ["clip_store", "clip_second", "abuf", "ua_ring", "mdma_usb_ring", "btr_pcm", "samples"],
        "DMA": ["mdma_usb_dma", "wifi_rxb", "wifi_txb"],
        "Voice pools": ["drum_pool", "plucks", "sparks_pool"],
        "Storage": ["groove_store", "storage_wire", "stored_rows", "project_work",
                    "sessions", "history", "mdma_backup_service.snapshot", "post_state", "scene_fx"],
        "Scope capture": ["scope", "lab_scope.trace"],
        "Drum masks": ["panel_drum", "panel_kick"],
    }
    return {
        "regions": {k: {"bytes": v, "limit": limit} for k, (v, limit) in regions.items()},
        "melody_xip": melody,
        **({"groove_xip": groove} if groove else {}),
        "selected_symbols": {group: {k: sizes[k] for k in keys} for group, keys in groups.items()},
        "stack_reserved": {s: span(s + "_top", s + "_lo") for s in ("ustack", "sstack")},
    }
