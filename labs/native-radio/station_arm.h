/* SPDX-License-Identifier: GPL-3.0-only
 * Explicit lab arming boundary between a local picker and qualified
 * transport. The UI never creates trust, entropy, clock or RX integrity
 * flags. Arm is boot/association-local; root storage is immutable and
 * caller-owned until revoke/stop. No persistent configuration. */
#ifndef MDMA_NATIVE_STATION_ARM_H
#define MDMA_NATIVE_STATION_ARM_H
#include "station_provision.h"
#include "station_catalog.h"
typedef struct {
    const br_x509_trust_anchor *anchors;
    size_t count;
    uint32_t boot,association;
} StationArm;
static inline void nsa_revoke(StationArm *a){*a=(StationArm){0};}
static inline int nsa_ready(StationArm *a,StationProvision *p,uint32_t association,uint32_t now)
{
    if(!a->association)return 0;
    uint32_t days,seconds;
    if(a->association!=association||!p->source||p->health.fault||
       !rt_clock_get(&p->clock,a->boot,now,&days,&seconds)){
        nsa_revoke(a);return 0;
    }
    return !hub_active();
}
static inline int nsa_arm(StationArm *a,StationProvision *p,const NativeStationSession *s,
        uint32_t association,int qualified_rx,const br_x509_trust_anchor *anchors,size_t count,
        uint32_t boot,uint32_t now)
{
    if(nsp_running(s))return 0; /* can't replace active trust source */
    nsa_revoke(a);
    if(!qualified_rx||!association||hub_active()||hub_native_active()||
       !radio_tls_anchors_valid(anchors,count))return 0;
    *a=(StationArm){anchors,count,boot,association};
    return nsa_ready(a,p,association,now);
}
/* Local preset picker may explicitly retune, but invalid input or lost
 * qualification is inert. Start consumes fresh screened entropy, and
 * selects only the supplied known preset. No fallback to browser. */
static inline int nsa_start(StationArm *a,StationProvision *p,NativeStationSession *s,
        struct wifi_ip *w,uint32_t association,const NativeStationOps *ops,
        const NativePreset *preset,uint32_t now)
{
    if(!preset||!preset->url||!w||!nsa_ready(a,p,association,now))return 0;
    /* Validate before retiring an existing source. The existing bounded
     * request overhead is <100 bytes; conservative preflight. */
    StationEndpoint endpoint;
    if(nsu_parse(&endpoint,preset->url,strlen(preset->url))!=NSU_OK||
       strlen(endpoint.host)+strlen(endpoint.path)+100>=512)return 0;
    if(nsp_running(s)){
        if(s->stats.report.preset==preset->choice)return 1;
        if(!nss_stop(s,s->epoch))return 0;
    }
    if(!nsp_begin(p,s,w,association,1,ops,preset->url,strlen(preset->url),
                  a->anchors,a->count,a->boot,now))return 0;
    s->stats.report.preset=preset->choice;return 1;
}
#endif
