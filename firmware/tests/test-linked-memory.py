# SPDX-License-Identifier: GPL-3.0-only
"""Unit checks for the link-time melody storage guard."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from memory_report import melody_flash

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
