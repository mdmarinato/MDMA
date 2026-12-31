/* SPDX-License-Identifier: GPL-3.0-only
 * Diagnostic-only insertion in pinned crt0 AFTER cli and old SP/SSP are
 * recorded, BEFORE assigning new SP/SSP or first C call. No use of stack,
 * no modification of guards, no interrupt enable. No production caller. */
    r3 = 0xa55aa55a
    r1 = _ustack_lo
    r2 = _ustack_top
90:
    r4 = r1 ^ r3
    [r1] = r4
    r1 += 4
    if (r1 < r2) goto 90b
    r1 = _sstack_lo
    r2 = _sstack_top
91:
    r4 = r1 ^ r3
    [r1] = r4
    r1 += 4
    if (r1 < r2) goto 91b
