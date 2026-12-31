/* SPDX-License-Identifier: GPL-3.0-only
 * Raw TCP adapter around the transport-independent PCM pipeline. */
#ifndef MDMA_NATIVE_RADIO_PIPELINE_H
#define MDMA_NATIVE_RADIO_PIPELINE_H
#include "tcp_client.h"
#include "pcm_pipeline.h"
static inline int rp_begin(RadioPipeline *p,NativeTcp *tcp,uint32_t pcm_epoch,RpWrite write,void *ctx)
{
    if(!tcp||(tcp->state!=NT_CONNECT&&tcp->state!=NT_BODY)||
       !rp_begin_ingest(p,tcp->ingest,tcp->epoch,pcm_epoch,write,ctx))return 0;
    p->tcp=tcp;return 1;
}
static inline void rp_stop(RadioPipeline *p)
{
    if(p->tcp&&p->tcp->epoch==p->epoch)nt_stop(p->tcp);
    rp_stop_ingest(p);
}
static inline int rp_fail(RadioPipeline *p){rp_stop(p);return p->state=RP_ERROR;}
static inline int rp_service(RadioPipeline *p,unsigned budget)
{
    if(p->state==RP_IDLE||p->state==RP_DONE||p->state==RP_ERROR)return p->state;
    NativeTcp *tcp=p->tcp;
    if(!tcp||!tcp->ingest||tcp->epoch!=p->epoch||tcp->state==NT_FAILED||tcp->state==NT_IDLE||
       !tcp->ingest->active||tcp->ingest->epoch!=p->epoch)return rp_fail_ingest(p);
    if(nt_drain(tcp)!=ERR_OK)return rp_fail_ingest(p);
    int result=rp_service_ingest(p,tcp->ingest,tcp->state==NT_DONE,budget);
    return result==RP_ERROR?rp_fail(p):result;
}
#endif
