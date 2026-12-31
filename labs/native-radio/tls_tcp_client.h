/* SPDX-License-Identifier: GPL-3.0-only
 * Foreground raw lwIP ciphertext transport. The sole native endpoint is
 * TCP 443; no plaintext fallback. Receive callbacks only retain a pbuf,
 * never run TLS/HTTP/PCM, and window credit follows consumed ciphertext.
 * Caller owns qualified TLS setup, playback and monotonic clock. */
#ifndef MDMA_TLS_TCP_CLIENT_H
#define MDMA_TLS_TCP_CLIENT_H
#include "tcp_client.h"
#include "tls_pump.h"
enum { TTC_IDLE,TTC_CONNECT,TTC_ACTIVE,TTC_DONE,TTC_FAILED };
enum { TTC_HANDSHAKE_MS=15000,TTC_STALL_MS=10000 };
#ifdef MDMA_NATIVE_CHAIN_RX_LAB
#ifndef MDMA_NATIVE_ONLY_LAB
#error "Native chain RX requires the native-only laboratory profile"
#endif
enum { TTC_HELD_CAP=4*TCP_MSS };
#endif
enum { TTC_WIRE_IO=1,TTC_WIRE_RESET=2 };
typedef struct {
    NativeTcp wire; /* reuse request, exact tuple, PCB and held buffer */
    RadioTlsPump pump;
    uint32_t started,last;
    unsigned state,transport_error;
} NativeTlsTcp;
static inline void ttc_abort_wire(NativeTlsTcp *c)
{
    struct tcp_pcb *pcb=c->wire.pcb;
    c->wire.pcb=0;nt_release(&c->wire);
    if(pcb){tcp_arg(pcb,0);tcp_err(pcb,0);tcp_recv(pcb,0);tcp_abort(pcb);}
}
static inline int ttc_fail(NativeTlsTcp *c,unsigned error)
{
    if(c->pump.state!=TLP_ERROR)tlp_fail(&c->pump,error);
    ttc_abort_wire(c);c->state=TTC_FAILED;return TTC_FAILED;
}
static inline int ttc_stop(NativeTlsTcp *c,uint32_t epoch)
{
    if(!epoch||epoch!=c->wire.epoch)return 0;
    tlp_stop(&c->pump,epoch);ttc_abort_wire(c);c->state=TTC_IDLE;return 1;
}
static inline void ttc_error(void *arg,err_t err)
{
    NativeTlsTcp *c=arg;
    c->wire.pcb=0;nt_release(&c->wire);c->transport_error=err==ERR_RST?TTC_WIRE_RESET:TTC_WIRE_IO;
}
static inline err_t ttc_recv(void *arg,struct tcp_pcb *pcb,struct pbuf *p,err_t err)
{
    NativeTlsTcp *c=arg;
    if(pcb!=c->wire.pcb||err!=ERR_OK){
        if(p)pbuf_free(p);
        if(pcb==c->wire.pcb)c->transport_error=err==ERR_RST?TTC_WIRE_RESET:TTC_WIRE_IO;
        return ERR_OK;
    }
    if(!p){c->wire.eof=1;return ERR_OK;}
#ifdef MDMA_NATIVE_CHAIN_RX_LAB
    /* The first callback can already contain a lwIP-coalesced chain.
     * Do not reject that indefinitely; only bound additional appends.
     * The TCP receive callback may deliver several segments during one
     * foreground netif drain. Retain them as an ordered pbuf chain up to
     * four nominal segments (well below the advertised window), without acknowledging ciphertext
     * consumption until BearSSL takes it. Reject an excess callback
     * wholly (lwIP keeps that pbuf) instead of partially ingesting it. */
    if(c->wire.held){
        if(c->wire.held->tot_len>TTC_HELD_CAP||p->tot_len>TTC_HELD_CAP-c->wire.held->tot_len)return ERR_MEM;
        pbuf_cat(c->wire.held,p); /* transfer ownership; no payload copy */
    }else{
        c->wire.held=p;c->wire.offset=0;
    }
#else
    if(c->wire.held)return ERR_MEM;
    c->wire.held=p;c->wire.offset=0;
#endif
    return ERR_OK;
}
static inline err_t ttc_connected(void *arg,struct tcp_pcb *pcb,err_t err)
{
    NativeTlsTcp *c=arg;
    if(pcb==c->wire.pcb&&err==ERR_OK)c->state=TTC_ACTIVE;
    else c->transport_error=err==ERR_RST?TTC_WIRE_RESET:TTC_WIRE_IO;
    return ERR_OK;
}
/* Already authenticated-policy-configured engine must have been freshly
 * reset by radio_tls_begin (handshake not yet completed); never use an
 * existing TLS session or send a plain request over this PCB. */
static inline int ttc_start(NativeTlsTcp *c,RadioIngest *ingest,const RadioRoute *route,
        uint32_t remote,uint16_t local_port,const char *host,const char *path,
        br_ssl_engine_context *engine,uint32_t pcm_epoch,TlsRetire retire,void *ctx,uint32_t now)
{
    if(!c||c->wire.pcb||(c->state!=TTC_IDLE&&c->state!=TTC_FAILED)||
       !ingest||ingest->active||!engine||!pcm_epoch||!retire||local_port<49153||
       !radio_next_hop(route,remote)||!nt_request(&c->wire,host,path))return 0;
    const char *verified_name=br_ssl_engine_get_server_name(engine),*requested=host;
    if(!verified_name||!requested)return 0;
    while(*verified_name&&*verified_name==*requested){++verified_name;++requested;}
    if(*verified_name||*requested||!(br_ssl_engine_current_state(engine)&BR_SSL_SENDREC))return 0;
    struct tcp_pcb *pcb=tcp_new();if(!pcb)return 0;
    ip4_addr_t local={lwip_htonl(route->local)},peer={lwip_htonl(remote)};
    if(tcp_bind(pcb,&local,local_port)!=ERR_OK){tcp_abort(pcb);return 0;}
    c->wire.ingest=ingest;c->wire.epoch=ri_begin(ingest);c->wire.flow=(RadioFlow){remote,local_port,443};
    c->wire.pcb=pcb;c->wire.eof=0;c->transport_error=0;c->started=c->last=now;c->state=TTC_CONNECT;
    if(!tlp_begin(&c->pump,engine,ingest,c->wire.epoch,pcm_epoch,
            (const uint8_t *)c->wire.request,c->wire.request_len,retire,ctx)){
        ri_stop(ingest);ttc_abort_wire(c);c->state=TTC_FAILED;return 0;
    }
    tcp_arg(pcb,c);tcp_recv(pcb,ttc_recv);tcp_err(pcb,ttc_error);
    if(tcp_connect(pcb,&peer,443,ttc_connected)!=ERR_OK){ttc_fail(c,TLE_IO);return 0;}
    return 1;
}
static inline int ttc_send(void *arg,const uint8_t *data,size_t n)
{
    NativeTlsTcp *c=arg;struct tcp_pcb *pcb=c->wire.pcb;
    if(!pcb||c->state!=TTC_ACTIVE)return -1;
    if(n>tcp_sndbuf(pcb))n=tcp_sndbuf(pcb);
    if(!n)return 0;
    err_t err=tcp_write(pcb,data,(u16_t)n,TCP_WRITE_FLAG_COPY);
    if(err==ERR_MEM)return 0;
    if(err!=ERR_OK)return -1;
    /* TCP owns the copy after successful enqueue even if output is delayed. */
    tcp_output(pcb);return (int)n;
}
/* Call from foreground after netif receive passes return. Each step is
 * bounded ciphertext feed or one BearSSL service action. No callback
 * re-entry into linker/crypto/mixer code. */
static inline int ttc_service(NativeTlsTcp *c,uint32_t epoch,uint32_t now,unsigned budget)
{
    if(epoch!=c->wire.epoch)return TTC_IDLE;
    if(c->state==TTC_IDLE||c->state==TTC_FAILED||c->state==TTC_DONE)return c->state;
    if(!tlp_live(&c->pump))return ttc_fail(c,TLE_STALE);
    if(c->transport_error)return ttc_fail(c,c->transport_error==TTC_WIRE_RESET?TLE_TCP_RESET:TLE_IO);
    if(!c->pump.handshake&&now-c->started>=TTC_HANDSHAKE_MS)return ttc_fail(c,TLE_TIMEOUT);
    if(c->state==TTC_CONNECT)return TTC_CONNECT;
    while(budget--){
        int state=tlp_service(&c->pump,epoch,ttc_send,c);
        if(state==TLP_ERROR)return ttc_fail(c,c->pump.error);
        if(state==TLP_DONE){
            if(c->wire.held)return ttc_fail(c,TLE_TLS); /* bytes after close */
            struct tcp_pcb *pcb=c->wire.pcb;
            if(!pcb){c->state=TTC_DONE;return TTC_DONE;}
            tcp_recv(pcb,0);tcp_arg(pcb,0);tcp_err(pcb,0);
            if(tcp_close(pcb)==ERR_OK){c->wire.pcb=0;c->state=TTC_DONE;return TTC_DONE;}
            tcp_arg(pcb,c);tcp_err(pcb,ttc_error);tcp_recv(pcb,ttc_recv);
            break;
        }
        if(state==TLP_PROGRESS)c->last=now;
        if(c->wire.held){
            uint8_t data[TLP_SLICE];size_t n=c->wire.held->tot_len-c->wire.offset;
            if(n>sizeof data)n=sizeof data;
            if(pbuf_copy_partial(c->wire.held,data,(u16_t)n,c->wire.offset)!=n)return ttc_fail(c,TLE_IO);
            size_t got=tlp_feed(&c->pump,epoch,data,n);
            if(got){c->wire.offset+=(uint16_t)got;tcp_recved(c->wire.pcb,(u16_t)got);c->last=now;}
            if(c->wire.offset==c->wire.held->tot_len)nt_release(&c->wire);
            if(!got&&state!=TLP_PROGRESS)break;
        }else if(state!=TLP_PROGRESS)break;
    }
    unsigned engine_state=br_ssl_engine_current_state(c->pump.engine);
    /* Leave clean peer close/alert writes to service before treating FIN
     * as truncation. Local full HTTP FIFO is not a network timeout. */
    if(c->wire.eof&&!c->wire.held&&(engine_state&BR_SSL_RECVREC)){
        tlp_transport_eof(&c->pump,epoch);return ttc_fail(c,c->pump.error);
    }
    if(engine_state&BR_SSL_RECVAPP)c->last=now;
    else if(now-c->last>=TTC_STALL_MS)return ttc_fail(c,TLE_TIMEOUT);
    return c->state;
}
#endif
