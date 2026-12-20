/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include <stdint.h>

/* One request, consumed before any SRAM is reused. The linker keeps these
 * three words outside both applications' crash logs and the ROM mailbox. */
enum { ADV_MIXER, ADV_USB, ADV_BT, ADV_EQ, ADV_DYNAMICS, ADV_MIDI, ADV_VISUAL, ADV_WIFI, ADV_COUNT };
typedef struct { uint32_t magic, inverse, page; } ModeRequest;
extern volatile ModeRequest mdma_request;
#define MODE_MAGIC 0x4D444D41u
static inline void mode_request(unsigned page)
{
    mdma_request.page = page;
    mdma_request.inverse = ~(MODE_MAGIC ^ page);
    mdma_request.magic = MODE_MAGIC;
}
static inline unsigned mode_consume(void)
{
    unsigned page = mdma_request.page;
    int valid = mdma_request.magic == MODE_MAGIC && mdma_request.inverse == ~(MODE_MAGIC ^ page);
    mdma_request.magic = 0;
    mdma_request.inverse = 0;
    return valid && page < ADV_COUNT ? page : ADV_COUNT;
}
