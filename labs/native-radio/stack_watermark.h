/* SPDX-License-Identifier: GPL-3.0-only
 * Read-only stack paint scan; diagnostic, NOT a guard or a peak proof.
 * A coincidentally unchanged word or unwritten reserved frame is invisible.
 * Caller must qualify startup paint, range and mode; no repaint on live stack. */
#ifndef MDMA_NATIVE_STACK_WATERMARK_H
#define MDMA_NATIVE_STACK_WATERMARK_H
#include <stdint.h>
#include <stddef.h>
#define NSW_MAGIC UINT32_C(0xa55aa55a)
typedef struct {uint32_t reserved_bytes,untouched_prefix_bytes,touched_span_bytes;} StackWatermark;
static inline int nsw_measure(const volatile uint32_t *words,size_t count,uint32_t address,StackWatermark *out)
{
    if(!words||!out||!count||count>UINT32_MAX/4u||(address&3u)||
        count>(UINT32_MAX-address)/4u)return 0;
    size_t i=0;
    while(i<count&&words[i]==((address+(uint32_t)i*4u)^NSW_MAGIC))++i;
    *out=(StackWatermark){(uint32_t)count*4u,(uint32_t)i*4u,(uint32_t)(count-i)*4u};return 1;
}
#endif
