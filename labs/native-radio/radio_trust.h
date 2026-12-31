/* SPDX-License-Identifier: GPL-3.0-only
 * Qualified-source handoff helpers; neither proves physical entropy nor
 * authenticates the initial UTC. Fail closed without independently trusted
 * inputs. No NTP/HTTP fallback, no guess from release/build date. */
#ifndef MDMA_RADIO_TRUST_H
#define MDMA_RADIO_TRUST_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "bearssl.h"
#include "radio_calendar.h"
enum { RT_DAY_SECONDS=86400, RT_MAX_AGE_MS=86400000, RT_SEED_WORDS=64 };
typedef struct {
    uint32_t boot,days,seconds,anchor_ms,last_elapsed;
    unsigned valid;
} RadioClock;
/* Fresh authenticated/provisioned UTC anchor per boot. The supplied clock
 * counter and boot identity must themselves be qualified by platform. */
static inline int rt_clock_anchor(RadioClock *c,int trusted,uint32_t boot,
        uint32_t days,uint32_t seconds,uint32_t now)
{
    if(!c)return 0;
    memset(c,0,sizeof *c);
    if(!trusted||!boot||days<719528u||days>3652424u||seconds>=RT_DAY_SECONDS)return 0;
    *c=(RadioClock){boot,days,seconds,now,0,1};return 1;
}
static inline int rt_clock_anchor_utc(RadioClock *c,int trusted,uint32_t boot,
        unsigned year,unsigned month,unsigned date,unsigned hour,unsigned minute,unsigned second,uint32_t now)
{
    uint32_t days,seconds;
    if(!c)return 0;
    if(!trusted||!rt_calendar_utc(year,month,date,hour,minute,second,&days,&seconds)){
        memset(c,0,sizeof *c);return 0;
    }
    return rt_clock_anchor(c,trusted,boot,days,seconds,now);
}
static inline int rt_clock_get(RadioClock *c,uint32_t boot,uint32_t now,uint32_t *days,uint32_t *seconds)
{
    if(!c||!days||!seconds||!c->valid)return 0;
    uint32_t elapsed=now-c->anchor_ms;
    /* Modulo wrap is safe within 24h. A reset/rollback, stale source or
     * exceeded age drops the anchor; no invented validation time.
     * Platform must poll/invalidate before a whole 32-bit wrap could
     * conceal elapsed time; target driver keeps idle clock serviced. */
    if(boot!=c->boot||elapsed<c->last_elapsed||elapsed>=RT_MAX_AGE_MS){c->valid=0;return 0;}
    uint32_t sec=c->seconds+elapsed/1000u;
    uint32_t day=c->days+sec/RT_DAY_SECONDS;
    if(day>3652424u){c->valid=0;return 0;}
    *days=day;*seconds=sec%RT_DAY_SECONDS;
    c->last_elapsed=elapsed;return 1;
}
typedef int (*RadioWordSource)(void *,uint32_t *);
typedef struct {uint32_t last;unsigned have,repeated,fault;} RadioEntropyHealth;
typedef struct {uint8_t tls_seed[32];uint16_t dns_id,dns_port,tcp_port;} RadioSeedMaterial;
static inline void rt_wipe(void *ptr,size_t n)
{volatile uint8_t *p=ptr;while(n--)*p++=0;}
/* Explicit reset only once source is independently qualified; never
 * automatically clear a fault to try another seed. */
static inline int rt_entropy_reset(RadioEntropyHealth *h,int qualified_source)
{
    if(!h||!qualified_source)return 0;
    memset(h,0,sizeof *h);return 1;
}
static inline void rt_derive(const uint8_t raw[32],const char *label,size_t len,uint8_t out[32])
{
    br_sha256_context c;br_sha256_init(&c);
    br_sha256_update(&c,label,len);br_sha256_update(&c,raw,32);br_sha256_out(&c,out);rt_wipe(&c,sizeof c);
}
/* A coarse stuck-bit/repetition screen, NOT SP800-90B qualification or a
 * min-entropy estimate. Thresholds are lab guardrails. Caller must already
 * have evidence of an appropriate raw entropy source. All 64 32-bit words
 * are hashed, then TLS seed and publicly observable DNS/ports are separately
 * domain-derived. Failure latches and clears every output byte. */
static inline int rt_seed_material(RadioEntropyHealth *h,int qualified_source,
        RadioWordSource read,void *ctx,RadioSeedMaterial *out)
{
    if(!out)return 0;
    rt_wipe(out,sizeof *out);
    if(!h||!qualified_source||!read||h->fault)return 0;
    br_sha256_context sha;br_sha256_init(&sha);
    uint8_t ones[32]={0},bytes[4],raw[32],ports[32];
    for(unsigned i=0;i<RT_SEED_WORDS;i++){
        uint32_t word=0;
        if(!read(ctx,&word))goto fail;
        if(h->have&&word==h->last){if(++h->repeated>=3u)goto fail;}
        else{h->last=word;h->have=1;h->repeated=1;}
        for(unsigned k=0;k<32;k++)ones[k]+=(uint8_t)((word>>k)&1u);
        for(unsigned k=0;k<4;k++)bytes[k]=(uint8_t)(word>>(24-8*k));
        br_sha256_update(&sha,bytes,sizeof bytes);
    }
    for(unsigned k=0;k<32;k++)if(ones[k]<8||ones[k]>56)goto fail;
    br_sha256_out(&sha,raw);
    rt_derive(raw,"MDMA_TLS_SEED_V1",16,out->tls_seed);
    rt_derive(raw,"MDMA_DNS_PORTS_V1",17,ports);
    out->dns_id=(uint16_t)(ports[0]<<8|ports[1]);
    out->dns_port=(uint16_t)(49153u+((ports[2]<<8|ports[3])%16383u));
    out->tcp_port=(uint16_t)(49153u+((ports[4]<<8|ports[5])%16383u));
    if(out->tcp_port==out->dns_port)out->tcp_port=out->tcp_port==65535u?49153u:(uint16_t)(out->tcp_port+1u);
    rt_wipe(raw,sizeof raw);rt_wipe(ports,sizeof ports);rt_wipe(bytes,sizeof bytes);rt_wipe(&sha,sizeof sha);
    return 1;
fail:
    h->fault=1;rt_wipe(raw,sizeof raw);rt_wipe(ports,sizeof ports);rt_wipe(bytes,sizeof bytes);rt_wipe(&sha,sizeof sha);
    return 0;
}
#endif
