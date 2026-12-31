/* SPDX-License-Identifier: GPL-3.0-only
 * Compare existing user repository pattern bytes with lab-only XIP index.
 * No generated musical material added or emitted by this test. */
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct {
    const int8_t *pluck;
    const uint8_t *pluck_density,*pluck_spacing;
    const int8_t *lead;
    const uint8_t *sparks_pitch,*sparks_density,*sparks_pan;
} MelodyPattern;
#include "mdma_melody_rows.h"
#include "mdma_melody_packed.h"
int main(void)
{
    unsigned rows=0;
    for(unsigned b=0;b<19;b++)for(unsigned s=0;s<4;s++)for(unsigned v=0;v<8;v++){
        const MelodyPattern *p=&melody_patterns[b][s][v];
        const void *ref[]={p->pluck,p->pluck_density,p->pluck_spacing,p->lead,p->sparks_pitch,p->sparks_density,p->sparks_pan};
        const uint8_t *q=melody_packed_patterns[b][s][v];
        for(unsigned lane=0;lane<7;lane++){assert(!memcmp(ref[lane],melody_packed_row(q,lane),16));++rows;}
    }
    assert(rows==4256);
    printf("Packed XIP index: %u existing rows bit-exact; %zu index bytes, %zu shared row bytes\n",
      rows,sizeof melody_packed_patterns,sizeof melody_packed_rows);
}
