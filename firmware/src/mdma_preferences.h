/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>
/* Offset 96 in the reserved header page follows the ownership stamp.
 * The city and Wi-Fi payloads keep their existing wire layouts. */
typedef struct {
    uint8_t skin,color,monitor,clock;
    uint8_t swing,release,bass,lead;
    uint8_t cc[8];
} GlobalPreferences;
_Static_assert(sizeof(GlobalPreferences)==16,"preference record size");
#define MDMA_PREF_TAG 0x44535400u
#define MDMA_PREF_V2_TAG 0x44536000u
#define MDMA_PREF_OFFSET 96u
#define MDMA_DISPLAY_VALUE_MASK 8191u
#define MDMA_DISPLAY_UNSET 8192u

static inline int mdma_pref_header(uint32_t word)
{
    return (word&~511u)==MDMA_PREF_TAG || (word&~MDMA_DISPLAY_VALUE_MASK)==MDMA_PREF_V2_TAG;
}
