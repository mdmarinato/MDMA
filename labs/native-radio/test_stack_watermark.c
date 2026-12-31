/* SPDX-License-Identifier: GPL-3.0-only */
#include "stack_watermark.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
    uint32_t words[128];const uint32_t address=0x1c74100;
    for(size_t i=0;i<128;i++)words[i]=(address+(uint32_t)i*4u)^NSW_MAGIC;
    StackWatermark w;
    assert(nsw_measure(words,128,address,&w)&&w.reserved_bytes==512&&w.untouched_prefix_bytes==512&&!w.touched_span_bytes);
    words[120]=0;words[124]=1;
    assert(nsw_measure(words,128,address,&w)&&w.untouched_prefix_bytes==480&&w.touched_span_bytes==32);
    words[5]=0;
    assert(nsw_measure(words,128,address,&w)&&w.untouched_prefix_bytes==20&&w.touched_span_bytes==492);
    words[0]=0;
    assert(nsw_measure(words,128,address,&w)&&!w.untouched_prefix_bytes&&w.touched_span_bytes==512);
    assert(!nsw_measure(words,0,address,&w)&&!nsw_measure(words,128,address+1,&w)&&
        !nsw_measure(words,128,UINT32_MAX-3,&w)&&!nsw_measure(words,128,address,0));
    puts("stack paint scan: untouched, sparse overwrite, full span, bounds; synthetic buffer only");
}
