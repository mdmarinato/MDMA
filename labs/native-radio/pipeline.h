/* SPDX-License-Identifier: GPL-3.0-only
 * Foreground-only integration of raw TCP, MP3 decoder and resampler.
 * Caller supplies the existing PCM owner. No device flag or network I/O
 * outside the raw client's in-memory qualification environment. */
#ifndef MDMA_NATIVE_RADIO_PIPELINE_H
#define MDMA_NATIVE_RADIO_PIPELINE_H
#include "tcp_client.h"
#include "stream_decoder.h"
#include "resample.h"
enum { RP_IDLE, RP_WAIT, RP_BLOCKED, RP_PROGRESS, RP_DONE, RP_ERROR };
enum { RP_BATCH=256 };
/* A whole batch must be accepted (1), retried (0), or rejected (-1).
 * Stop the PCM owner separately when the caller wants to discard audio. */
typedef int (*RpWrite)(void *,uint32_t,const uint8_t *,uint32_t);
typedef struct {
    NativeTcp *tcp;
    RadioDecoder decoder;
    RadioResampler resample;
    RpWrite write;
    void *ctx;
    uint32_t epoch,pcm_epoch;
    size_t consumed;
    unsigned count,state,bad,decoded;
    int16_t batch[RP_BATCH*2];
} RadioPipeline;
static inline int rp_begin(RadioPipeline *p,NativeTcp *tcp,uint32_t pcm_epoch,RpWrite write,void *ctx)
{
    if(!tcp||!tcp->ingest||!tcp->ingest->active||!pcm_epoch||!write||
       (tcp->state!=NT_CONNECT&&tcp->state!=NT_BODY))return 0;
    memset(p,0,sizeof *p);p->tcp=tcp;p->epoch=tcp->epoch;p->pcm_epoch=pcm_epoch;
    p->write=write;p->ctx=ctx;p->state=RP_PROGRESS;
    rd_begin(&p->decoder,p->epoch);return 1;
}
static inline int rp_flush(RadioPipeline *p)
{
    if(!p->count)return 1;
    int ok=p->write(p->ctx,p->pcm_epoch,(const uint8_t *)p->batch,p->count*4u);
    if(ok<0)p->bad=1;
    if(ok<=0)return 0;
    p->count=0;return 1;
}
static inline int rp_frame(void *ctx,int16_t l,int16_t r)
{
    RadioPipeline *p=ctx;
    if(p->count==RP_BATCH&&!rp_flush(p))return 0;
    p->batch[2*p->count]=l;p->batch[2*p->count+1]=r;++p->count;
    return 1;
}
static inline int rp_pcm(void *ctx,const int16_t *pcm,unsigned n,unsigned channels,unsigned hz)
{
    RadioPipeline *p=ctx;
    if(!p->resample.hz&&!rs_begin(&p->resample,hz,channels)){p->bad=1;return 0;}
    if(p->resample.hz!=hz||p->resample.channels!=channels||p->consumed>n){p->bad=1;return 0;}
    p->consumed+=rs_push(&p->resample,pcm+p->consumed*channels,n-p->consumed,rp_frame,p);
    if(p->consumed!=n)return 0;
    p->consumed=0;return 1;
}
static inline void rp_stop(RadioPipeline *p)
{
    if(p->tcp&&p->tcp->epoch==p->epoch)nt_stop(p->tcp);
    p->count=0;p->consumed=0;p->state=RP_IDLE;
}
static inline int rp_fail(RadioPipeline *p){rp_stop(p);return p->state=RP_ERROR;}
/* Budget is decoder steps, not a target timing guarantee. On EOF wait for
 * TCP to confirm the HTTP response, then flush only the finite final tail. */
static inline int rp_service(RadioPipeline *p,unsigned budget)
{
    if(p->state==RP_IDLE||p->state==RP_DONE||p->state==RP_ERROR)return p->state;
    NativeTcp *tcp=p->tcp;
    if(tcp->epoch!=p->epoch||tcp->state==NT_FAILED||tcp->state==NT_IDLE||
       !tcp->ingest->active||tcp->ingest->epoch!=p->epoch)return rp_fail(p);
    if(nt_drain(tcp)!=ERR_OK)return rp_fail(p);
    while(budget--){
        if(p->decoded){
            if(tcp->state!=NT_DONE)return p->state=RP_WAIT;
            if(!rs_finish(&p->resample,rp_frame,p)||!rp_flush(p))
                return p->bad?rp_fail(p):(p->state=RP_BLOCKED);
            return p->state=RP_DONE;
        }
        int s=rd_step(&p->decoder,tcp->ingest,p->epoch,rp_pcm,p);
        if(s==RD_ERROR||p->bad)return rp_fail(p);
        if(s==RD_WAIT)return p->state=RP_WAIT;
        if(s==RD_BLOCKED)return p->state=RP_BLOCKED;
        if(s==RD_DONE)p->decoded=1;
    }
    return p->state=RP_PROGRESS;
}
#endif
