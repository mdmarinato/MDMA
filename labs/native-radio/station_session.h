/* SPDX-License-Identifier: GPL-3.0-only
 * Foreground lifecycle joining pinned Wi-Fi route, exclusive shared netif,
 * TCP443/TLS, HTTP/MP3 and the real PCM owner. Driver must provide qualified
 * association/receive integrity, time and entropy before start. No UI or
 * hardware activation from this header; no public server fixtures. */
#ifndef MDMA_NATIVE_STATION_SESSION_H
#define MDMA_NATIVE_STATION_SESSION_H
#include "station_route.h" /* after wifi_ip.c in the station unity */
#include "tls_tcp_client.h"
#include "pcm_pipeline.h"
#include "mdma_hub.h"
#include "station_url.h"
#include "station_status.h"
enum { NSS_IDLE,NSS_ROUTE,NSS_STREAM,NSS_DONE,NSS_FAILED };
enum { NSE_NONE,NSE_ROUTE,NSE_TLS,NSE_IO,NSE_PCM,NSE_LEASE,NSE_TRUST,NSE_FIRST_AUDIO,NSE_PREBUFFER,NSE_MEDIA_STALL };
enum { NSS_FRAME_MAX=576, NSS_FIRST_AUDIO_MS=30000, NSS_PREBUFFER_MS=45000, NSS_MEDIA_STALL_MS=15000 };
typedef struct {
    uint8_t *(*tx_buffer)(void *,size_t *capacity);
    int (*tx_frame)(void *,size_t length);
    uint32_t (*pcm_begin)(void *);
    RpWrite pcm_write;
    int (*pcm_finish)(void *,uint32_t);
    int (*pcm_stop)(void *,uint32_t);
    unsigned (*pcm_fill)(void *);
    void *ctx;
} NativeStationOps;
typedef struct {
    RadioStation route;
    NativeTlsTcp tcp;
    RadioIngest ingest;
    RadioPipeline pipeline;
    br_ssl_client_context tls;
    br_x509_minimal_context validator;
    uint8_t tls_buffer[RADIO_TLS_SESSION_CAP];
    uint8_t control[NSS_FRAME_MAX];
    char path[NSS_PATH_MAX];
    NativeStationOps ops;
    StationStats stats;
    struct wifi_ip *lease;
    uint32_t epoch,association,now,pcm,media_at,media_frames;
    unsigned state,error,net_owned,pcm_owned,queued,pcm_finished;
} NativeStationSession;

static inline void nss_retire_pcm(void *ctx,uint32_t epoch)
{
    NativeStationSession *s=ctx;
    if(s->pcm_owned&&s->pcm==epoch){
        rp_stop_ingest(&s->pipeline);
        s->ops.pcm_stop(s->ops.ctx,epoch);s->pcm_owned=0;
    }
}
static inline void nss_cleanup(NativeStationSession *s)
{
    if(s->tcp.wire.epoch==s->ingest.epoch&&s->ingest.epoch&&s->tcp.state!=TTC_IDLE)
        ttc_stop(&s->tcp,s->tcp.wire.epoch);
    if(s->net_owned){hub_native_close();s->net_owned=0;}
    if(s->pcm_owned)nss_retire_pcm(s,s->pcm);
    s->queued=0;s->lease=0;
}
static inline int nss_fail(NativeStationSession *s,unsigned error)
{
    StationStatus *d=&s->stats.report;
    d->phase=NSD_FAILED;d->error=error;
    d->route_error=s->route.error;
    if(s->state==NSS_STREAM){d->transport_error=s->tcp.pump.error;d->tls_error=s->tcp.pump.tls_error;}
    nss_cleanup(s);s->error=error;return s->state=NSS_FAILED;
}
static inline int nss_stop(NativeStationSession *s,uint32_t epoch)
{
    if(!s||!epoch||s->epoch!=epoch)return 0;
    nss_cleanup(s);sr_stop(&s->route,epoch);s->state=NSS_IDLE;s->stats.report.phase=NSD_IDLE;return 1;
}
/* The start API deliberately requires explicit qualified receive integrity,
 * clock and entropy. The current physical driver has not proved them.
 * UTC/entropy/trust anchors are caller-provisioned, never inferred from
 * unauthenticated DNS or the built-in timer. Ops remain valid for session. */
static inline int nss_begin(NativeStationSession *s,struct wifi_ip *w,uint32_t association,
        int qualified_rx,const NativeStationOps *ops,const char *host,const char *path,
        const br_x509_trust_anchor *anchors,size_t count,int trusted_time,uint32_t days,uint32_t seconds,
        int trusted_entropy,const uint8_t *seed,size_t seed_n,
        uint16_t dns_id,uint16_t dns_port,uint16_t tcp_port,uint32_t now)
{
    if(!s||!w||!association||!qualified_rx||!ops||!ops->tx_buffer||!ops->tx_frame||
       !ops->pcm_begin||!ops->pcm_write||!ops->pcm_finish||!ops->pcm_stop||!ops->pcm_fill||
       !host||!path||path[0]!='/'||!trusted_time||!trusted_entropy||
       (s->state!=NSS_IDLE&&s->state!=NSS_DONE&&s->state!=NSS_FAILED)||
       hub_active()||hub_native_active())return 0;
    size_t n=0;
    for(const char *p=path;*p;p++){
        unsigned c=(unsigned char)*p;if(c<=32||c>126||n>=sizeof s->path-1)return 0;
        ++n;
    }
    size_t hn=0;
    while(hn<DNS_NAME&&host[hn])++hn;
    if(!nsu_target(path,n)||!nsu_host(host,hn)||!nt_request(&s->tcp.wire,host,path))return 0;
    memcpy(s->path,path,n+1);
    if(++s->epoch==0)++s->epoch;
    sr_stop(&s->route,s->route.epoch);
    if(!sr_begin(&s->route,w,s->epoch,association,trusted_entropy,dns_id,dns_port,tcp_port,host))return 0;
    if(!radio_tls_begin(&s->tls,&s->validator,anchors,count,s->tls_buffer,sizeof s->tls_buffer,
        s->route.dns.name,trusted_time,days,seconds,trusted_entropy,seed,seed_n)){
        sr_stop(&s->route,s->epoch);return 0;
    }
    s->ops=*ops;s->lease=w;s->association=association;s->now=now;
    s->pcm=s->ops.pcm_begin(s->ops.ctx);
    if(!s->pcm){sr_stop(&s->route,s->epoch);s->lease=0;return 0;}
    s->pcm_owned=1;s->queued=0;s->pcm_finished=0;s->error=0;s->state=NSS_ROUTE;nst_reset(&s->stats,s->epoch);return 1;
}
/* Output called by the shared stack, already foreground. Use only driver
 * staging; actual WDMA tail/padding/tx acceptance handled by ops. */
static inline int nss_ip_output(void *ctx,uint32_t ip,const uint8_t *data,uint32_t n)
{
    NativeStationSession *s=ctx;
    if(!s->lease||ip!=s->route.flow.remote)return -1;
    size_t cap;uint8_t *f=s->ops.tx_buffer(s->ops.ctx,&cap);
    if(!f)return -1;
    size_t len=sr_send_tcp(&s->route,s->lease,s->epoch,s->association,s->now,data,n,f,cap);
    return len?s->ops.tx_frame(s->ops.ctx,len):-1;
}
/* Necessary station RX conditions, not proof of hardware MIC/replay
 * correctness. The provisioner must still qualify the physical RX path. */
static inline int nss_frame_eligible(uint8_t wcid,const uint8_t *f,size_t n)
{return wcid==1&&f&&n>=32&&(f[1]&0x40u)!=0;}

/* Called by already-integrity-checked RX driver. It only queues one
 * matching control candidate or one exact TCP packet into Hub's existing
 * bounded queue. No TLS, DNS parse, PCM publication or transmission here.
 * Returns 1 for claimed native frame; unclaimed frames go to legacy RX. */
static inline int nss_receive(NativeStationSession *s,uint32_t epoch,uint32_t association,
        uint32_t now,const uint8_t *frame,size_t len)
{
    if(!s||epoch!=s->epoch||association!=s->association||!s->lease||
       (s->state!=NSS_ROUTE&&s->state!=NSS_STREAM))return 0;
    size_t ip_n=0;
    if(s->state==NSS_STREAM){
        const uint8_t *ip=sr_receive_tcp(&s->route,s->lease,epoch,association,now,frame,len,&ip_n);
        if(ip){hub_native_input(ip,(uint32_t)ip_n);return 1;}
    }
    size_t h=0;
    if(s->route.state==SR_DNS_WAIT){
        h=rl_header(&s->route.link,frame,len,0x0800u);
        if(!h||len-h<28||frame[h+9]!=17||radio_be32(frame+h+12)!=s->route.dns.server||
           radio_be32(frame+h+16)!=s->route.link.route.local||
           radio_be16(frame+h+20)!=53||radio_be16(frame+h+22)!=s->route.dns.port)return 0;
    }else if(s->route.state==SR_DNS_ARP||s->route.state==SR_REMOTE_ARP||s->route.state==SR_RENEW
#ifdef MDMA_NATIVE_EARLY_ARP_LAB
             ||(s->route.state==SR_READY&&s->route.link.probes)
#endif
            ){
        h=rl_header(&s->route.link,frame,len,0x0806u);
        if(!h||len-h<28||radio_be16(frame+h+6)!=2||radio_be32(frame+h+14)!=s->route.link.hop||
           radio_be32(frame+h+24)!=s->route.link.route.local)return 0;
    }else return 0;
    if(!s->queued&&len<=sizeof s->control){memcpy(s->control,frame,len);s->queued=(unsigned)len;}
    return 1;
}
/* One bounded station frame per call, then queue drain and limited
 * TCP/decoder service. Real-time limits still need target timing. */
static inline int nss_poll(NativeStationSession *s,struct wifi_ip *w,uint32_t association,uint32_t now,
        unsigned tcp_budget,unsigned decode_budget)
{
    if(s->state!=NSS_ROUTE&&s->state!=NSS_STREAM)return s->state;
    if(!w||w!=s->lease||association!=s->association||!sr_check(&s->route,w,s->epoch,association))
        return nss_fail(s,NSE_LEASE);
    s->now=now;
    if(s->queued){
        sr_receive_control(&s->route,w,s->epoch,association,now,s->control,s->queued);
        s->queued=0;
    }
    size_t cap;uint8_t *f=s->ops.tx_buffer(s->ops.ctx,&cap);
    if(!f)return nss_fail(s,NSE_IO);
    int n=sr_poll(&s->route,w,s->epoch,association,now,f,cap);
    if(n<0)return nss_fail(s,NSE_ROUTE);
    if(n&&s->ops.tx_frame(s->ops.ctx,(size_t)n))return nss_fail(s,NSE_IO);
    if(s->state==NSS_ROUTE&&sr_ready(&s->route,w,s->epoch,association,now)){
        RadioRoute *r=&s->route.link.route;RadioFlow *flow=&s->route.flow;
        if(hub_native_open(r->local,r->mask,r->gateway,flow->remote,flow->local_port,nss_ip_output,s))
            return nss_fail(s,NSE_IO);
        s->net_owned=1;
        if(!ttc_start(&s->tcp,&s->ingest,r,flow->remote,flow->local_port,s->route.dns.name,s->path,
                      &s->tls.eng,s->pcm,nss_retire_pcm,s,now)||
           !rp_begin_ingest(&s->pipeline,&s->ingest,s->tcp.wire.epoch,s->pcm,s->ops.pcm_write,s->ops.ctx))
            return nss_fail(s,NSE_TLS);
        s->media_at=now;s->media_frames=0;s->state=NSS_STREAM;
    }
    if(s->state==NSS_STREAM){
        if(!hub_native_active())return nss_fail(s,NSE_IO);
        hub_native_poll(w->ip);
        int transport=ttc_service(&s->tcp,s->tcp.wire.epoch,now,tcp_budget);
        if(transport==TTC_FAILED)return nss_fail(s,NSE_TLS);
        int audio=rp_service_ingest(&s->pipeline,&s->ingest,transport==TTC_DONE,decode_budget);
        if(audio==RP_ERROR)return nss_fail(s,NSE_PCM);
        /* Ciphertext progress alone is not media progress. Before a single
         * resampled frame is accepted by the pipeline, its local PCM FIFO
         * cannot be full; an absolute connection-age deadline cannot confuse
         * normal steady-state mixer backpressure with an initial stall. */
        if(!rp_resampler(&s->pipeline)->primed&&now-s->tcp.started>=NSS_FIRST_AUDIO_MS)
            return nss_fail(s,NSE_FIRST_AUDIO);
        /* Count successful writes, not instantaneous fill, which the ISR
         * may reduce before this poll. A finite authenticated tail can be
         * primed below the ordinary limit and is expressly exempt. */
        if(s->pipeline.initial_accepted<MDMA_NATIVE_PRIME_FRAMES&&
           !(transport==TTC_DONE&&audio==RP_DONE)&&now-s->tcp.started>=NSS_PREBUFFER_MS)
            return nss_fail(s,NSE_PREBUFFER);
        /* Once initial prebuffer is qualified, the decoder must keep
         * delivering complete frames. Do not penalize an actual blocked
         * sink or a locally full prebuffer; neither implies peer starvation.
         * An authenticated finite stream is allowed to drain. */
        if(s->pipeline.initial_accepted<MDMA_NATIVE_PRIME_FRAMES||
           s->pipeline.decoder.frames!=s->media_frames||
           audio==RP_BLOCKED||s->ops.pcm_fill(s->ops.ctx)>=MDMA_NATIVE_PRIME_FRAMES){
            s->media_frames=s->pipeline.decoder.frames;s->media_at=now;
        }else if(transport!=TTC_DONE&&now-s->media_at>=NSS_MEDIA_STALL_MS)
            return nss_fail(s,NSE_MEDIA_STALL);
        if(transport==TTC_DONE&&audio==RP_DONE){
            if(!s->pcm_finished){
                if(!s->ops.pcm_finish(s->ops.ctx,s->pcm))return nss_fail(s,NSE_PCM);
                s->pcm_finished=1;
            }
            if(!s->ops.pcm_fill(s->ops.ctx)){
                s->stats.report.phase=NSD_DONE;
                nss_cleanup(s);sr_stop(&s->route,s->epoch);return s->state=NSS_DONE;
            }
        }
    }
    return s->state;
}
/* Called after a foreground poll. Separate end timestamp avoids reading
 * a clock in RX/PCM callbacks. Sampled high water is not an exact maximum
 * between samples; no secrets or mutable session pointers leave here. */
static inline void nss_observe(NativeStationSession *s,uint32_t begin,uint32_t end)
{
    StationStatus *d=&s->stats.report;
    nst_timing(&s->stats,begin,end);
    if(s->state==NSS_ROUTE){d->phase=NSD_ROUTE;return;}
    if(s->state!=NSS_STREAM)return;
    unsigned fill=s->ops.pcm_fill(s->ops.ctx);
    nst_max(&d->pcm_high,fill);nst_max(&d->fifo_high,s->ingest.used);
    if(s->pipeline.state==RP_BLOCKED||s->tcp.pump.state==TLP_BLOCKED)nst_count(&d->blocked);
    if(!s->tcp.pump.handshake)d->phase=NSD_HANDSHAKE;
    else if(s->tcp.pump.request_at!=s->tcp.pump.request_size)d->phase=NSD_HTTP;
    else if(s->tcp.state==TTC_DONE)d->phase=NSD_DRAIN;
    else d->phase=fill?NSD_PCM:NSD_BUFFER;
}
static inline int nss_report(const NativeStationSession *s,uint32_t epoch,StationStatus *out)
{
    if(!out||!epoch||epoch!=s->stats.report.epoch)return 0;
    *out=s->stats.report;return 1;
}
#endif
