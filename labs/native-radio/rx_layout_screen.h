/* SPDX-License-Identifier: GPL-3.0-only
 * Pinned Wi-Fi DMA descriptor boundary observation only. No payload,
 * addresses or keys returned. An unclassified trailer is NOT proof
 * of CRC/MIC/decrypt/replay validity and never changes admission. */
#ifndef MDMA_NATIVE_RX_LAYOUT_SCREEN_H
#define MDMA_NATIVE_RX_LAYOUT_SCREEN_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
enum { RXB_IDLE,RXB_RUNNING,RXB_DONE,RXB_TIMEOUT,RXB_ABORTED };
enum { RXB_MIN=64,RXB_MAX=512,RXB_TIMEOUT_MS=10000,RXB_RXWI=16 };
typedef struct {
    uint32_t association,elapsed_ms;
    uint16_t target,observed,malformed,eligible,other;
    uint16_t gap[2][5]; /* exact 0,1,2,3, >=4 bytes after MPDU */
    uint16_t tail_count[2],tail_ones[2][32]; /* candidate only */
    unsigned state;
} RxLayoutReport;
typedef struct {RxLayoutReport report;uint32_t began;} RxLayoutScreen;
static inline int rxb_begin(RxLayoutScreen *s,uint32_t association,unsigned limit,uint32_t now)
{
    if(!association||limit<RXB_MIN||limit>RXB_MAX||s->report.state==RXB_RUNNING)return 0;
    memset(s,0,sizeof *s);s->began=now;s->report.association=association;s->report.target=(uint16_t)limit;
    s->report.state=RXB_RUNNING;return 1;
}
static inline void rxb_finish(RxLayoutScreen *s,unsigned state,uint32_t now)
{s->report.state=state;s->report.elapsed_ms=now-s->began;}
static inline void rxb_service(RxLayoutScreen *s,uint32_t association,uint32_t now)
{
    if(s->report.state!=RXB_RUNNING)return;
    if(!association||association!=s->report.association)rxb_finish(s,RXB_ABORTED,now);
    else if(now-s->began>=RXB_TIMEOUT_MS)rxb_finish(s,RXB_TIMEOUT,now);
}
static inline void rxb_observe(RxLayoutScreen *s,uint32_t association,uint32_t now,
        const uint8_t *fr,size_t n,size_t mpdu)
{
    rxb_service(s,association,now);
    RxLayoutReport *r=&s->report;
    if(r->state!=RXB_RUNNING)return;
    ++r->observed;
    if(!fr||n<RXB_RXWI||mpdu>n-RXB_RXWI||mpdu<2)++r->malformed;
    else{
        /* The exact existing necessary WCID/Protected criterion, not
         * evidence that hardware authenticates the received frame. */
        unsigned cat=(mpdu>=32&&fr[0]==1&&(fr[RXB_RXWI+1]&0x40u))?1u:0u;
        if(cat)++r->eligible;else ++r->other;
        size_t gap=n-RXB_RXWI-mpdu;
        ++r->gap[cat][gap<4?gap:4];
        if(gap>=4){
            /* Only bytes entirely OUTSIDE the declared MPDU and within
             * reported n. Never use the extra four DMA transfer bytes,
             * never treat this candidate as a known RXD word. */
            const uint8_t *p=fr+n-4;
            for(unsigned i=0;i<32;i++)r->tail_ones[cat][i]+=(uint16_t)((p[i/8u]>>(i&7u))&1u);
            ++r->tail_count[cat];
        }
    }
    if(r->observed==r->target)rxb_finish(s,RXB_DONE,now);
}
static inline void rxb_report(const RxLayoutScreen *s,RxLayoutReport *out)
{
    *out=s->report;
    /* Avoid any candidate trailer bit data from tiny cohorts; these are
     * counts, never individual frame contents. */
    for(unsigned cat=0;cat<2;cat++)if(out->tail_count[cat]<32)
        memset(out->tail_ones[cat],0,sizeof out->tail_ones[cat]);
}
#endif
