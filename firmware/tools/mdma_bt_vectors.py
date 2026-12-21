# SPDX-License-Identifier: GPL-3.0-only
"""Give the TX translation unit private IRQ entries, including assembly labels."""
from pathlib import Path
import sys

bsp = Path(sys.argv[1]) / "src/bsp"
text = (bsp / "chip/fm1_bredr.h").read_text()
for label in ("isr_bti_bt", "isr_bti_slot", "bti_bt_irq", "bti_slot_irq"):
    if label not in text:
        raise SystemExit(f"Missing BR/EDR vector {label}")
    text = text.replace(label, "tx_" + label)
(bsp / "tx").mkdir(exist_ok=True)
(bsp / "tx/fm1_bredr.h").write_text(text)
# BLE vectors are always owned by the receiver translation unit. Link the
# shared protocol implementations once, using their public headers here.
text = (bsp / "chip/fm1_ble.h").read_text()
first = text.index('__asm__(".section .text.isr_ble_event')
end = text.index('extern void isr_ble_event', first)
(bsp / "tx/fm1_ble.h").write_text(text[:first] + text[end:])
for unit in ("bt_inq", "bt_page"):
    text = (bsp.parent / "bt/br" / (unit + ".c")).read_text()
    for name in ("bt_inq_core", "bt_sha256", "bt_safer"):
        header = "bt_inq" if name == "bt_inq_core" else name
        text = text.replace(f'#include "{name}.c"', f'#include "{header}.h"')
    (bsp / "tx" / (unit + ".c")).write_text(text)
# The LMP and L2CAP units contain private helpers used by the source. Give
# their exported functions private names without touching the receiver.
import re
aliases = []
for unit in ("bt_lmp", "bt_l2cap"):
    text = (bsp.parent / "bt/br" / (unit + ".c")).read_text()
    names = re.findall(r"^(?:uint32_t |int |const char \*)(bt?l_\w+)\(", text, re.M)
    aliases.extend(f"#define {name} tx_{name}" for name in names)
(bsp / "tx/tx_aliases.h").write_text("\n".join(aliases) + "\n")
