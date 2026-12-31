/* SPDX-License-Identifier: GPL-3.0-only
 * Finite diagnostic screening of an explicitly selected word source.
 * Aggregates only, never a TLS seed, entropy estimate or qualification.
 * No raw words retained/exported after completion/cancel. One read per
 * foreground poll >=4ms apart; controller must prevent TLS overlap. */
#ifndef MDMA_NATIVE_RNG_SCREEN_H
#define MDMA_NATIVE_RNG_SCREEN_H
#include <stdint.h>
#include <string.h>
enum { RBS_IDLE,RBS_RUNNING,RBS_DONE,RBS_ABORTED,RBS_FAILED };
enum { RBS_REPEAT=1,RBS_BIAS=2,RBS_NO_TRANSITION=4,RBS_NIBBLES=8,RBS_ZERO=16 };
enum { RBS_MIN=64,RBS_MAX=4096,RBS_GAP_MS=4 };
typedef int (*RbsRead)(void *,uint32_t *);
typedef struct {
    uint32_t association,elapsed_ms,max_gap_ms;
    uint16_t target,count,equal,max_run,zeros,all_ones;
    uint16_t ones[32],transitions[32],low_nibble[16];
    unsigned state,flags;
} RngScreenReport;
typedef struct {
    RngScreenReport report;
    uint32_t began,last_at,last;
    uint16_t run;
} RngScreen;
static inline int rbs_begin(RngScreen *b,uint32_t association,unsigned count,uint32_t now)
{
    if(!b||!association||count<RBS_MIN||count>RBS_MAX||b->report.state==RBS_RUNNING)return 0;
    memset(b,0,sizeof *b);b->report.association=association;b->report.target=(uint16_t)count;
    b->report.state=RBS_RUNNING;b->began=b->last_at=now;return 1;
}
static inline void rbs_finish(RngScreen *b,unsigned state,uint32_t now)
{
    RngScreenReport *r=&b->report;r->state=state;r->elapsed_ms=now-b->began;
    b->last=0;b->run=0;
    if(state!=RBS_DONE)return;
    if(r->max_run>=3)r->flags|=RBS_REPEAT;
    if(r->zeros||r->all_ones)r->flags|=RBS_ZERO;
    for(unsigned i=0;i<32;i++){
        if(r->ones[i]<r->count/8||r->ones[i]>r->count-r->count/8)r->flags|=RBS_BIAS;
        if(!r->transitions[i])r->flags|=RBS_NO_TRANSITION;
    }
    for(unsigned i=0;i<16;i++)if(!r->low_nibble[i])r->flags|=RBS_NIBBLES;
}
static inline void rbs_abort(RngScreen *b,uint32_t now)
{if(b->report.state==RBS_RUNNING)rbs_finish(b,RBS_ABORTED,now);}
static inline int rbs_poll(RngScreen *b,uint32_t association,uint32_t now,RbsRead read,void *ctx)
{
    RngScreenReport *r=&b->report;
    if(r->state!=RBS_RUNNING)return r->state;
    if(!association||association!=r->association||!read){rbs_abort(b,now);return r->state;}
    uint32_t gap=now-b->last_at;
    if(r->count&&gap<RBS_GAP_MS)return RBS_RUNNING;
    uint32_t word=0;
    if(!read(ctx,&word)){rbs_finish(b,RBS_FAILED,now);return r->state;}
    uint32_t changed=word^b->last;
    if(r->count){
        if(gap>r->max_gap_ms)r->max_gap_ms=gap;
        if(!changed){++r->equal;++b->run;}else b->run=1;
    }else b->run=1;
    if(b->run>r->max_run)r->max_run=b->run;
    for(unsigned i=0;i<32;i++){
        r->ones[i]+=(uint16_t)((word>>i)&1u);
        if(r->count)r->transitions[i]+=(uint16_t)((changed>>i)&1u);
    }
    ++r->low_nibble[word&15u];r->zeros+=(word==0);r->all_ones+=(word==UINT32_MAX);
    ++r->count;b->last=word;b->last_at=now;
    if(r->count==r->target)rbs_finish(b,RBS_DONE,now);
    return r->state;
}
#endif
