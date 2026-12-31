/* SPDX-License-Identifier: GPL-3.0-only
 * Foreground nonblocking authenticated record-to-HTTP ingest seam.
 * Caller owns TCP lifetime, timeout, engine storage and PCM generation.
 * No unencrypted fallback; a failed stream retires only its own epoch. */
#ifndef MDMA_NATIVE_TLS_PUMP_H
#define MDMA_NATIVE_TLS_PUMP_H
#include "ingest.h"
#include "tls_profile.h"
enum { TLP_IDLE,TLP_WAIT,TLP_BLOCKED,TLP_PROGRESS,TLP_DONE,TLP_ERROR };
enum { TLE_NONE,TLE_STALE,TLE_RECORD_SIZE,TLE_TLS,TLE_HTTP,TLE_TRUNCATED,TLE_IO,TLE_TIMEOUT,TLE_REDIRECT,TLE_TCP_RESET };
enum { TLP_SLICE=512 };
/* Writer accepts a prefix (0 blocked, -1 failure), never holds the pointer.
 * Retire callback must validate its PCM generation; caller stops TCP after
 * observing TLP_ERROR/TLP_IDLE. No action on another transport generation. */
typedef int (*TlsCipherWrite)(void *,const uint8_t *,size_t);
typedef void (*TlsRetire)(void *,uint32_t);
typedef struct {
    br_ssl_engine_context *engine;
    RadioIngest *ingest;
    const uint8_t *request;
    uint32_t epoch,pcm_epoch;
    size_t request_size,request_at;
    TlsRetire retire;
    void *ctx;
    unsigned state,error,handshake,retired;
    int tls_error;
} RadioTlsPump;
static inline int tlp_live(const RadioTlsPump *p)
{
    return p->ingest&&p->ingest->active&&p->epoch==p->ingest->epoch;
}
static inline void tlp_retire(RadioTlsPump *p)
{
    if(!p->retired){
        if(tlp_live(p))ri_stop(p->ingest);
        if(p->retire)p->retire(p->ctx,p->pcm_epoch);
        p->retired=1;
    }
}
static inline int tlp_fail(RadioTlsPump *p,unsigned reason)
{
    tlp_retire(p);p->error=reason;p->state=TLP_ERROR;return TLP_ERROR;
}
static inline int tlp_stop(RadioTlsPump *p,uint32_t epoch)
{
    if(!epoch||epoch!=p->epoch)return 0;
    tlp_retire(p);p->state=TLP_IDLE;return 1;
}
/* Must be called only following successful radio_tls_begin(), which resets
 * client to handshake, and a fresh caller-owned HTTP ingest generation.
 * The immutable bounded request stays available until stop. */
static inline int tlp_begin(RadioTlsPump *p,br_ssl_engine_context *engine,RadioIngest *ingest,
        uint32_t epoch,uint32_t pcm_epoch,const uint8_t *request,size_t n,TlsRetire retire,void *ctx)
{
    if(!p||!engine||!ingest||!ingest->active||!epoch||ingest->epoch!=epoch||
       !pcm_epoch||!request||!n||n>511||!retire||
       !(br_ssl_engine_current_state(engine)&BR_SSL_SENDREC))return 0;
    memset(p,0,sizeof *p);p->engine=engine;p->ingest=ingest;p->epoch=epoch;p->pcm_epoch=pcm_epoch;
    p->request=request;p->request_size=n;p->retire=retire;p->ctx=ctx;p->state=TLP_PROGRESS;return 1;
}
static inline int tlp_closed(RadioTlsPump *p)
{
    p->tls_error=br_ssl_engine_last_error(p->engine);
    if(p->tls_error)return tlp_fail(p,p->tls_error==BR_ERR_TOO_LARGE?TLE_RECORD_SIZE:TLE_TLS);
    if(!p->handshake||p->request_at!=p->request_size||!ri_eof(p->ingest,p->epoch))
        return tlp_fail(p,TLE_TRUNCATED);
    /* Successful finish keeps ingest active to allow the decoder to drain.
     * Caller retires PCM after finite tail drains. */
    return p->state=TLP_DONE;
}
/* Ciphertext accepted only while engine can receive a record. The return
 * count is the exact transport prefix consumed, not number of plaintext
 * bytes; caller must keep unconsumed ciphertext for a later service pass. */
static inline size_t tlp_feed(RadioTlsPump *p,uint32_t epoch,const uint8_t *data,size_t n)
{
    if(epoch!=p->epoch||p->state==TLP_IDLE||p->state==TLP_ERROR||p->state==TLP_DONE||(!data&&n))return 0;
    if(!tlp_live(p)){tlp_fail(p,TLE_STALE);return 0;}
    if(!(br_ssl_engine_current_state(p->engine)&BR_SSL_RECVREC))return 0;
    size_t room;uint8_t *out=br_ssl_engine_recvrec_buf(p->engine,&room);
    if(n>room)n=room;
    if(n>TLP_SLICE)n=TLP_SLICE;
    if(n){memcpy(out,data,n);br_ssl_engine_recvrec_ack(p->engine,n);}
    return n;
}
/* One foreground service action; caller budgets repetitions. Crypto
 * performed by BearSSL itself is not bounded in target execution time. */
static inline int tlp_service(RadioTlsPump *p,uint32_t epoch,TlsCipherWrite send,void *arg)
{
    if(epoch!=p->epoch)return TLP_IDLE;
    if(p->state==TLP_IDLE||p->state==TLP_ERROR||p->state==TLP_DONE)return p->state;
    if(!tlp_live(p))return tlp_fail(p,TLE_STALE);
    unsigned state=br_ssl_engine_current_state(p->engine);
    if(state&BR_SSL_CLOSED)return tlp_closed(p);
    if(state&BR_SSL_SENDREC){
        size_t n;uint8_t *data=br_ssl_engine_sendrec_buf(p->engine,&n);
        if(n>TLP_SLICE)n=TLP_SLICE;
        int accepted=send?send(arg,data,n):-1;
        if(accepted<0||(size_t)accepted>n)return tlp_fail(p,TLE_IO);
        if(!accepted)return p->state=TLP_BLOCKED;
        br_ssl_engine_sendrec_ack(p->engine,(size_t)accepted);return p->state=TLP_PROGRESS;
    }
    if(state&BR_SSL_RECVAPP){
        if(!p->handshake||p->request_at!=p->request_size)return tlp_fail(p,TLE_TLS);
        size_t n;uint8_t *data=br_ssl_engine_recvapp_buf(p->engine,&n);
        if(n>TLP_SLICE)n=TLP_SLICE;
        size_t accepted=ri_feed(p->ingest,p->epoch,data,n);
        unsigned h=p->ingest->http.state;
        if(h==RH_REDIRECT)return tlp_fail(p,TLE_REDIRECT);
        if(h==RH_ERROR||(h==RH_DONE&&accepted<n))return tlp_fail(p,TLE_HTTP);
        if(!accepted)return p->state=TLP_BLOCKED;
        br_ssl_engine_recvapp_ack(p->engine,accepted);return p->state=TLP_PROGRESS;
    }
    if(state&BR_SSL_SENDAPP){
        p->handshake=1; /* first SENDAPP follows authenticated handshake */
        if(p->request_at<p->request_size){
            size_t room;uint8_t *out=br_ssl_engine_sendapp_buf(p->engine,&room);
            size_t n=p->request_size-p->request_at;if(n>room)n=room;
            if(n>TLP_SLICE)n=TLP_SLICE;
            if(!n)return p->state=TLP_WAIT;
            memcpy(out,p->request+p->request_at,n);p->request_at+=n;
            br_ssl_engine_sendapp_ack(p->engine,n);
            if(p->request_at==p->request_size)br_ssl_engine_flush(p->engine,0);
            return p->state=TLP_PROGRESS;
        }
    }
    return p->state=TLP_WAIT;
}
/* raw TCP FIN is not authenticated end-of-stream. Only a clean TLS close
 * plus valid HTTP end is accepted. Stale FIN cannot retire new generation. */
static inline int tlp_transport_eof(RadioTlsPump *p,uint32_t epoch)
{
    if(epoch!=p->epoch)return TLP_IDLE;
    if(p->state==TLP_IDLE||p->state==TLP_ERROR||p->state==TLP_DONE)return p->state;
    if(!tlp_live(p))return tlp_fail(p,TLE_STALE);
    if(br_ssl_engine_current_state(p->engine)&BR_SSL_CLOSED)return tlp_closed(p);
    return tlp_fail(p,TLE_TRUNCATED);
}
#endif
