/* SPDX-License-Identifier: GPL-3.0-only
 * Explicitly opted-in, finite reconnection policy. Never retries security,
 * certificate/clock/lease, redirect, malformed media, PCM or local IO
 * failures. Every retry must pass a NEW qualified native start. */
#ifndef MDMA_NATIVE_STATION_RETRY_H
#define MDMA_NATIVE_STATION_RETRY_H
#include "station_session.h"
enum { NRR_LIMIT=3,NRR_STALE_MS=30000 };
typedef struct {
    uint32_t epoch,association,failed_at,delay;
    unsigned enabled,choice,attempts,pending;
} StationRetry;
static inline void nrr_cancel(StationRetry *r)
{unsigned enabled=r->enabled;*r=(StationRetry){0};r->enabled=enabled;}
static inline void nrr_enable(StationRetry *r,int enabled)
{
    if(!enabled&&r->pending)nrr_cancel(r);
    r->enabled=!!enabled;
}
static inline void nrr_begin(StationRetry *r,unsigned choice,uint32_t association,uint32_t epoch)
{
    nrr_cancel(r);r->choice=choice;r->association=association;r->epoch=epoch;
}
static inline int nrr_transient(const StationStatus *s)
{
    if(s->phase!=NSD_FAILED)return 0;
    if(s->error==NSE_ROUTE)
        return s->route_error==SRE_ARP||s->route_error==SRE_DNS_TIMEOUT;
    return s->error==NSE_TLS&&!s->tls_error&&
        (s->transport_error==TLE_TIMEOUT||s->transport_error==TLE_TCP_RESET);
}
static inline int nrr_fail(StationRetry *r,const StationStatus *s,uint32_t association,uint32_t now)
{
    if(!r->enabled||!r->epoch||r->epoch!=s->epoch||r->association!=association||r->pending||
       r->attempts>=NRR_LIMIT||!nrr_transient(s))return 0;
    r->delay=1000u<<r->attempts;++r->attempts;r->failed_at=now;r->pending=1;return 1;
}
static inline int nrr_due(StationRetry *r,uint32_t association,uint32_t now,int qualified)
{
    if(!r->pending)return 0;
    uint32_t elapsed=now-r->failed_at;
    if(!r->enabled||!qualified||association!=r->association||elapsed>=NRR_STALE_MS){
        nrr_cancel(r);return 0;
    }
    return elapsed>=r->delay;
}
static inline int nrr_started(StationRetry *r,uint32_t association,uint32_t epoch)
{
    if(!r->pending||!epoch||epoch==r->epoch||association!=r->association)return 0;
    r->epoch=epoch;r->pending=0;return 1;
}
#endif
