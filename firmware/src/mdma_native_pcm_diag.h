/* SPDX-License-Identifier: GPL-3.0-only
 * Native generation-only receiver counters. Foreground snapshots under
 * the existing short IRQ exclusion; no per-sample telemetry writes.
 * Accepted and played are modulo counter deltas, valid for <24h session
 * at 44.1k stereo frame rate. Underflow != clean authenticated EOF. */
#pragma once
#include <stdint.h>
enum { MDMA_NATIVE_PRIME_FRAMES=4096 };
typedef struct {
    uint32_t epoch,accepted,played,discarded,primes,underruns;
    unsigned active,finished;
} NativePcmReport;
