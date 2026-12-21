/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>
enum { BG_SIDE=60, BG_SIZE=BG_SIDE*BG_SIDE };
/* A single, session-only RGB332 tile. Restore the original skin on reset.
 * Expand to byte-swapped RGB565 at low brightness behind the controls. */
static inline void background_draw(uint16_t *dst,unsigned rows,const uint8_t *image)
{
    if(!image || rows>240)return;
    for(unsigned y=0;y<rows;y++){
        const uint8_t *src=image+(y/4)*BG_SIDE;
        for(unsigned x=0;x<BG_SIDE;x++){
            unsigned p=src[x];
            unsigned colour=((p>>5)<<11) | (((p>>2)&7)<<6) | ((p&3)*2);
            uint16_t pixel=(uint16_t)((colour>>8)|(colour<<8));
            for(unsigned j=0;j<4;j++)*dst++=pixel;
        }
    }
}
