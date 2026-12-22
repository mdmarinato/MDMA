/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MDMA_LINK_H
#define MDMA_LINK_H
#include <stdint.h>
#include <stdbool.h>

enum { MDMA_LINK_CC_STATUS=0xbf, MDMA_LINK_CC_NUMBER=20,
       MDMA_LINK_CC_UP=1, MDMA_LINK_CC_DOWN=127, MDMA_LINK_CC_EXPIRY_MS=20 };

typedef struct { bool armed,lost; uint8_t pending; } MdmaLink;

static inline uint32_t mdma_link_packet(unsigned value)
{
    if(value!=MDMA_LINK_CC_UP && value!=MDMA_LINK_CC_DOWN)return 0;
    return 0x0bu | (uint32_t)MDMA_LINK_CC_STATUS<<8 |
           (uint32_t)MDMA_LINK_CC_NUMBER<<16 | (uint32_t)value<<24;
}

static inline bool mdma_link_recent(uint32_t now,uint32_t arrived)
{
    return now-arrived<MDMA_LINK_CC_EXPIRY_MS;
}
static inline void mdma_link_disarm(MdmaLink *link)
{
    link->armed=link->lost=false;
    link->pending=0;
}

static inline void mdma_link_disconnect(MdmaLink *link)
{
    if(link->armed)link->lost=true;
    link->armed=false;
    link->pending=0;
}

/* Send one sign-coded event per panel scan, not a delayed burst. Return
 * whether the detent was consumed, even if the armed session just expired. */
static inline bool mdma_link_detent(MdmaLink *link,int delta,bool ready)
{
    if(link->lost)return true; /* Never fall back to local gain mid-gesture. */
    if(!link->armed)return false;
    if(!ready)mdma_link_disconnect(link);
    else if(delta)link->pending=delta>0?MDMA_LINK_CC_UP:MDMA_LINK_CC_DOWN;
    return true;
}
#endif
