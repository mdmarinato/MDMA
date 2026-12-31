/* SPDX-License-Identifier: GPL-3.0-only
 * Bounded foreground ingest: no allocation or ISR access.
 * One transport generation owns the compressed ring. Stale events drop. */
#ifndef MDMA_RADIO_INGEST_H
#define MDMA_RADIO_INGEST_H
#include "http_stream.h"
#ifdef MDMA_NATIVE_INGEST_CAP
#if !defined(MDMA_NATIVE_ONLY_LAB) || !defined(MDMA_NATIVE_FULL_RECORD_LAB)
#error Larger compressed buffer is limited to the native-only full-record lab
#endif
#if MDMA_NATIVE_INGEST_CAP!=4096 && MDMA_NATIVE_INGEST_CAP!=8192 && MDMA_NATIVE_INGEST_CAP!=16384
#error Native compressed capacity must be 4, 8 or 16 KiB
#endif
enum { RI_CAP=MDMA_NATIVE_INGEST_CAP, RI_SLICE=512 };
#elif defined(MDMA_NATIVE_FULL_RECORD_LAB)
/* A 4 KiB compressed FIFO still holds several complete bounded MP3
 * frames. Reallocate 4 KiB to the 16 KiB TLS record path, not PCM. */
enum { RI_CAP=4096, RI_SLICE=512 };
#else
enum { RI_CAP=8192, RI_SLICE=512 };
#endif
typedef struct {
    RadioHttp http;
    uint8_t data[RI_CAP];
    size_t head,used;
    uint32_t epoch;
    unsigned active;
} RadioIngest;
static inline uint32_t ri_begin(RadioIngest *r)
{
    if(++r->epoch==0)++r->epoch;
    r->active=1;r->head=r->used=0;rh_init(&r->http);
    return r->epoch;
}
static inline void ri_stop(RadioIngest *r)
{
    r->active=0;r->head=r->used=0;rh_init(&r->http);
}
static inline int ri_sink(void *arg,const uint8_t *p,size_t n)
{
    RadioIngest *r=arg;
    if(n>RI_CAP-r->used)return 0;
    size_t tail=(r->head+r->used)%RI_CAP,first=RI_CAP-tail;
    if(first>n)first=n;
    memcpy(r->data+tail,p,first);memcpy(r->data,p+first,n-first);
    r->used+=n;return 1;
}
/* Caller retains unconsumed bytes; stale generation consumes none and must
 * be discarded by caller, not retried. A bounded slice prevents the
 * all-or-nothing HTTP sink from deadlocking when the ring has little room. */
static inline size_t ri_feed(RadioIngest *r,uint32_t epoch,const uint8_t *p,size_t n)
{
    if(!r->active||epoch!=r->epoch||(!p&&n))return 0;
    size_t accepted=0;
    while(accepted<n&&r->http.state<RH_DONE&&r->used<RI_CAP){
        size_t step=n-accepted,space=RI_CAP-r->used;
        if(step>space)step=space;
        if(step>RI_SLICE)step=RI_SLICE;
        size_t got=rh_feed(&r->http,p+accepted,step,ri_sink,r);
        accepted+=got;
        if(got<step)break;
    }
    if(r->http.state==RH_ERROR){r->used=r->head=0;}
    return accepted;
}
static inline size_t ri_peek(const RadioIngest *r,uint32_t epoch,uint8_t *p,size_t n)
{
    if(!r->active||epoch!=r->epoch||(!p&&n))return 0;
    if(n>r->used)n=r->used;
    if(!n)return 0;
    size_t first=RI_CAP-r->head;
    if(first>n)first=n;
    memcpy(p,r->data+r->head,first);memcpy(p+first,r->data,n-first);
    return n;
}
static inline int ri_consume(RadioIngest *r,uint32_t epoch,size_t n)
{
    if(!r->active||epoch!=r->epoch||n>r->used)return 0;
    r->head=(r->head+n)%RI_CAP;r->used-=n;return 1;
}
static inline int ri_eof(RadioIngest *r,uint32_t epoch)
{
    if(!r->active||epoch!=r->epoch)return 0;
    if(!rh_eof(&r->http)){r->used=r->head=0;return 0;}
    return 1;
}
#endif
