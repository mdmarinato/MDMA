/* SPDX-License-Identifier: GPL-3.0-only
 * Explicit independently qualified time/entropy handoff into the native
 * station session. No actual clock, physical RNG or CA bundle is supplied
 * by this helper. The source callback/context must remain live and
 * represent the SAME qualified source until explicit reprovisioning. */
#ifndef MDMA_NATIVE_STATION_PROVISION_H
#define MDMA_NATIVE_STATION_PROVISION_H
#include "radio_trust.h"
#include "station_session.h"
enum { NSP_OK,NSP_ACTIVE,NSP_URL,NSP_CLOCK,NSP_ENTROPY,NSP_SESSION };
typedef struct {
    RadioClock clock;
    RadioEntropyHealth health;
    RadioWordSource source;
    void *source_ctx;
    uint32_t session_epoch;
    unsigned error;
} StationProvision;
static inline int nsp_running(const NativeStationSession *s)
{return s->state==NSS_ROUTE||s->state==NSS_STREAM;}
static inline int nsp_clock(StationProvision *p,const NativeStationSession *s,
        int qualified,uint32_t boot,uint32_t days,uint32_t seconds,uint32_t now)
{
    if(nsp_running(s))return 0;
    return rt_clock_anchor(&p->clock,qualified,boot,days,seconds,now);
}
static inline int nsp_source(StationProvision *p,const NativeStationSession *s,
        int qualified,RadioWordSource read,void *ctx)
{
    if(nsp_running(s))return 0;
    if(!qualified||!read){p->source=0;p->source_ctx=0;return 0;}
    if(!rt_entropy_reset(&p->health,qualified))return 0;
    p->source=read;p->source_ctx=ctx;return 1;
}
/* Do not consume entropy on absent RX qualification, invalid endpoint,
 * anchor, or concurrent ownership. Every accepted attempt gets fresh
 * material; there is no fallback to previous seed or transaction IDs.
 * The low level begin must synchronously consume the seed (BearSSL copies
 * it); wipe transient material and endpoint before returning. */
static inline int nsp_begin(StationProvision *p,NativeStationSession *s,struct wifi_ip *w,
        uint32_t association,int qualified_rx,const NativeStationOps *ops,
        const char *url,size_t url_n,const br_x509_trust_anchor *anchors,size_t count,
        uint32_t boot,uint32_t now)
{
    if(nsp_running(s)||hub_active()||hub_native_active()){p->error=NSP_ACTIVE;return 0;}
    if(!qualified_rx||!w||!association||!radio_tls_anchors_valid(anchors,count)){p->error=NSP_SESSION;return 0;}
    StationEndpoint endpoint;
    if(nsu_parse(&endpoint,url,url_n)!=NSU_OK){p->error=NSP_URL;return 0;}
    if(!nt_request(&s->tcp.wire,endpoint.host,endpoint.path)){
        rt_wipe(&endpoint,sizeof endpoint);p->error=NSP_URL;return 0;
    }
    unsigned error=NSP_CLOCK;
    uint32_t days,seconds;
    if(rt_clock_get(&p->clock,boot,now,&days,&seconds)){
        RadioSeedMaterial seed;
        error=NSP_ENTROPY;
        if(rt_seed_material(&p->health,p->source!=0,p->source,p->source_ctx,&seed)){
            error=NSP_SESSION;
            if(nss_begin(s,w,association,qualified_rx,ops,endpoint.host,endpoint.path,
                         anchors,count,1,days,seconds,1,seed.tls_seed,sizeof seed.tls_seed,
                         seed.dns_id,seed.dns_port,seed.tcp_port,now)){
                error=NSP_OK;p->session_epoch=s->epoch;
            }
        }
        rt_wipe(&seed,sizeof seed);
    }
    rt_wipe(&endpoint,sizeof endpoint);
    p->error=error;return error==NSP_OK;
}
/* Active session must retain its provisioned clock and exact epoch.
 * Expiry/rollback/reboot retires native netif, ciphertext and PCM; no
 * insecure restart. boot identity comes from the qualified platform. */
static inline int nsp_poll(StationProvision *p,NativeStationSession *s,struct wifi_ip *w,
        uint32_t association,uint32_t boot,uint32_t now,unsigned tcp_budget,unsigned decode_budget)
{
    if(!nsp_running(s))return s->state;
    uint32_t days,seconds;
    if(s->epoch!=p->session_epoch||!rt_clock_get(&p->clock,boot,now,&days,&seconds)){
        p->error=NSP_CLOCK;return nss_fail(s,NSE_TRUST);
    }
    return nss_poll(s,w,association,now,tcp_budget,decode_budget);
}
#endif
