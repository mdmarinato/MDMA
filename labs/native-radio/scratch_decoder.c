/* SPDX-License-Identifier: GPL-3.0-only
 * Compile twice under distinct symbols to compare decoder implementations
 * in one host process. Code is CC0 minimp3; no production firmware changes. */
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#define MINIMP3_NO_SIMD
#include "minimp3.h"
