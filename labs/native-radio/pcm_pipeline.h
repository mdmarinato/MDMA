/* SPDX-License-Identifier: GPL-3.0-only
 * Foreground-only shared HTTP ingest, MP3 decoder and resampler.
 * Caller supplies the existing PCM owner. No device flag or network I/O
 * outside the host qualification environment. */
#ifndef MDMA_NATIVE_PCM_PIPELINE_H
#define MDMA_NATIVE_PCM_PIPELINE_H
#include "stream_decoder.h"
#include "resample.h"
#ifdef MDMA_NATIVE_AA_LAB
#include "resample_antialias.h"
#endif
#include "mdma_native_pcm_diag.h"
enum { RP_IDLE, RP_WAIT, RP_BLOCKED, RP_PROGRESS, RP_DONE, RP_ERROR };
enum { RP_BATCH=256 };
/* A whole batch must be accepted (1), retried (0), or rejected (-1).
 * Stop the PCM owner separately when the caller wants to discard audio. */
typedef int (*RpWrite)(void *,uint32_t,const uint8_t *,uint32_t);
typedef struct {
    struct NativeTcp *tcp;
    RadioDecoder decoder;
#ifdef MDMA_NATIVE_AA_LAB
    RadioAA aa;
#else
    RadioResampler resample;
#endif
    RpWrite write;
    void *ctx;
    uint32_t epoch,pcm_epoch;
    size_t consumed;
    unsigned count,state,bad,decoded,initial_accepted;
    int16_t batch[RP_BATCH*2];
} RadioPipeline;
/* Core accepts an already-owned HTTP ingest generation; TCP and TLS
 * drivers can share the same decoder, resampler and physical PCM owner. */
static inline int rp_begin_ingest(RadioPipeline *p,RadioIngest *ingest,uint32_t epoch,
        uint32_t pcm_epoch,RpWrite write,void *ctx)
{
    if(!p||!ingest||!ingest->active||!epoch||ingest->epoch!=epoch||!pcm_epoch||!write)return 0;
    memset(p,0,sizeof *p);p->epoch=epoch;p->pcm_epoch=pcm_epoch;
    p->write=write;p->ctx=ctx;p->state=RP_PROGRESS;
    rd_begin(&p->decoder,p->epoch);return 1;
}
static inline int rp_flush(RadioPipeline *p)
{
    if(!p->count)return 1;
    int ok=p->write(p->ctx,p->pcm_epoch,(const uint8_t *)p->batch,p->count*4u);
    if(ok<0)p->bad=1;
    if(ok<=0)return 0;
    if(p->initial_accepted<MDMA_NATIVE_PRIME_FRAMES){
        p->initial_accepted+=p->count;
        if(p->initial_accepted>MDMA_NATIVE_PRIME_FRAMES)
            p->initial_accepted=MDMA_NATIVE_PRIME_FRAMES;
    }
    p->count=0;return 1;
}
static inline int rp_frame(void *ctx,int16_t l,int16_t r)
{
    RadioPipeline *p=ctx;
    if(p->count==RP_BATCH&&!rp_flush(p))return 0;
    p->batch[2*p->count]=l;p->batch[2*p->count+1]=r;++p->count;
    return 1;
}
static inline RadioResampler *rp_resampler(RadioPipeline *p)
{
#ifdef MDMA_NATIVE_AA_LAB
    return &p->aa.linear;
#else
    return &p->resample;
#endif
}
static inline int rp_pcm(void *ctx,const int16_t *pcm,unsigned n,unsigned channels,unsigned hz)
{
    RadioPipeline *p=ctx;
    RadioResampler *r=rp_resampler(p);
#ifdef MDMA_NATIVE_AA_LAB
    if(!r->hz&&!raa_begin(&p->aa,hz,channels)){p->bad=1;return 0;}
#else
    if(!r->hz&&!rs_begin(r,hz,channels)){p->bad=1;return 0;}
#endif
    if(r->hz!=hz||r->channels!=channels||p->consumed>n){p->bad=1;return 0;}
#ifdef MDMA_NATIVE_AA_LAB
    p->consumed+=raa_push(&p->aa,pcm+p->consumed*channels,n-p->consumed,rp_frame,p);
#else
    p->consumed+=rs_push(r,pcm+p->consumed*channels,n-p->consumed,rp_frame,p);
#endif
    if(p->consumed!=n)return 0;
    p->consumed=0;return 1;
}
static inline void rp_stop_ingest(RadioPipeline *p)
{p->count=0;p->consumed=0;p->state=RP_IDLE;}
static inline int rp_fail_ingest(RadioPipeline *p)
{rp_stop_ingest(p);return p->state=RP_ERROR;}
/* Budget is decoder steps, not a target timing guarantee. On EOF wait for
 * TCP to confirm the HTTP response, then flush only the finite final tail. */
static inline int rp_service_ingest(RadioPipeline *p,RadioIngest *ingest,int transport_done,unsigned budget)
{
    if(p->state==RP_IDLE||p->state==RP_DONE||p->state==RP_ERROR)return p->state;
    if(!ingest||!ingest->active||ingest->epoch!=p->epoch)return rp_fail_ingest(p);
    while(budget--){
        if(p->decoded){
            if(!transport_done)return p->state=RP_WAIT;
#ifdef MDMA_NATIVE_AA_LAB
            if(!raa_finish(&p->aa,rp_frame,p)||!rp_flush(p))
#else
            if(!rs_finish(&p->resample,rp_frame,p)||!rp_flush(p))
#endif
                return p->bad?rp_fail_ingest(p):(p->state=RP_BLOCKED);
            return p->state=RP_DONE;
        }
        int s=rd_step(&p->decoder,ingest,p->epoch,rp_pcm,p);
        if(s==RD_ERROR||p->bad)return rp_fail_ingest(p);
        if(s==RD_WAIT)return p->state=RP_WAIT;
        if(s==RD_BLOCKED)return p->state=RP_BLOCKED;
        if(s==RD_DONE)p->decoded=1;
    }
    return p->state=RP_PROGRESS;
}
#endif
