/* SPDX-License-Identifier: GPL-3.0-only
 * Exact byte/value comparison of existing repository pattern storage.
 * No extra musical data is generated, output or added to source control. */
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct {uint16_t hit[6];int8_t note[16];uint16_t accent,slide;} GroovePattern;
#include "mdma_groove_patterns.h"
#include "mdma_groove_packed.h"
int main(void)
{
    unsigned patterns=0;
    for(unsigned city=0;city<19;city++)for(unsigned scene=0;scene<4;scene++)for(unsigned v=0;v<8;v++){
        const GroovePattern *ref=&groove_patterns[city][scene][v];
        uint16_t id=groove_packed_patterns[city][scene][v];
        assert((id&511u)<sizeof groove_packed_drums/sizeof groove_packed_drums[0]);
        assert((id>>9)<sizeof groove_packed_basses/sizeof groove_packed_basses[0]);
        assert(!memcmp(ref->hit,groove_packed_hits(id),sizeof ref->hit));
        const GrooveBassRow *bass=groove_packed_bass(id);
        assert(!memcmp(ref->note,bass->note,sizeof ref->note)&&ref->accent==bass->accent&&ref->slide==bass->slide);
        ++patterns;
    }
    size_t stored=sizeof groove_packed_patterns+sizeof groove_packed_drums+sizeof groove_packed_basses;
    assert(patterns==608&&stored<sizeof groove_patterns);
    printf("Groove split-index: %u exact patterns, %zu -> %zu bytes (%zu saved before accessor code)\n",
           patterns,sizeof groove_patterns,stored,sizeof groove_patterns-stored);
}
