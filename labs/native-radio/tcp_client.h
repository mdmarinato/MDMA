/* SPDX-License-Identifier: GPL-3.0-only
 * Raw lwIP foreground client lab for a known, fixture-only HTTP endpoint.
 * DNS, authenticated TLS, real Wi-Fi link and redirect handling are not
 * implemented. Do not use this to fetch public station audio. */
#ifndef MDMA_NATIVE_TCP_CLIENT_H
#define MDMA_NATIVE_TCP_CLIENT_H
#include "ingest.h"
#include "route.h"
#include "lwip/tcp.h"
enum { NT_IDLE,NT_CONNECT,NT_BODY,NT_DONE,NT_FAILED };
typedef struct NativeTcp {
    RadioIngest *ingest;
    struct tcp_pcb *pcb;
    struct pbuf *held;
    RadioFlow flow;
    uint32_t epoch;
    uint16_t offset,request_len;
    unsigned state,eof;
    char request[512];
} NativeTcp;
static inline void nt_release(NativeTcp *c)
{
    if(c->held)pbuf_free(c->held);
    c->held=0;c->offset=0;
}
static inline void nt_stop(NativeTcp *c)
{
    struct tcp_pcb *pcb=c->pcb;
    c->pcb=0;nt_release(c);
    if(c->ingest && c->ingest->epoch==c->epoch)ri_stop(c->ingest);
    c->state=NT_IDLE;c->eof=0;
    if(pcb){tcp_arg(pcb,0);tcp_err(pcb,0);tcp_abort(pcb);}
}
static inline err_t nt_fail(NativeTcp *c)
{
    nt_stop(c);c->state=NT_FAILED;return ERR_ABRT;
}
static inline void nt_error(void *arg,err_t err)
{
    NativeTcp *c=arg;(void)err;
    c->pcb=0;nt_release(c);
    if(c->ingest && c->ingest->epoch==c->epoch)ri_stop(c->ingest);
    c->state=NT_FAILED;
}
static inline err_t nt_recv(void *,struct tcp_pcb *,struct pbuf *,err_t);
static inline err_t nt_drain(NativeTcp *c)
{
    if(!c->pcb)return ERR_OK;
    if(!c->ingest || !c->ingest->active || c->ingest->epoch!=c->epoch)return nt_fail(c);
    if(c->held){
        uint8_t data[512];
        while(c->offset<c->held->tot_len){
            size_t n=c->held->tot_len-c->offset;
            if(n>sizeof data)n=sizeof data;
            if(pbuf_copy_partial(c->held,data,(u16_t)n,c->offset)!=n)return nt_fail(c);
            size_t got=ri_feed(c->ingest,c->epoch,data,n);
            if(c->ingest->http.state==RH_ERROR||c->ingest->http.state==RH_REDIRECT)return nt_fail(c);
            c->offset+=(uint16_t)got;
            if(got)tcp_recved(c->pcb,(u16_t)got);
            if(got<n){
                if(c->ingest->http.state==RH_DONE)return nt_fail(c);
                break;
            }
        }
        if(c->offset==c->held->tot_len)nt_release(c);
    }
    if(c->eof&&!c->held){
        if(!ri_eof(c->ingest,c->epoch))return nt_fail(c);
        struct tcp_pcb *pcb=c->pcb;
        tcp_recv(pcb,0);tcp_arg(pcb,0);tcp_err(pcb,0);
        if(tcp_close(pcb)==ERR_OK){c->pcb=0;c->state=NT_DONE;}
        else {tcp_arg(pcb,c);tcp_err(pcb,nt_error);tcp_recv(pcb,nt_recv);}
    }
    return ERR_OK;
}
static inline err_t nt_recv(void *arg,struct tcp_pcb *pcb,struct pbuf *p,err_t err)
{
    NativeTcp *c=arg;
    if(err!=ERR_OK||pcb!=c->pcb){if(p)pbuf_free(p);return nt_fail(c);}
    if(!p){c->eof=1;return nt_drain(c);}
    /* Already accepted ownership of another pbuf: lwIP may retry this
     * unconsumed pbuf later. Do not partially consume ERR_MEM callbacks. */
    if(c->held)return ERR_MEM;
    c->held=p;c->offset=0;
    return nt_drain(c);
}
static inline err_t nt_connected(void *arg,struct tcp_pcb *pcb,err_t err)
{
    NativeTcp *c=arg;
    if(err!=ERR_OK||pcb!=c->pcb)return nt_fail(c);
    c->state=NT_BODY;
    if(tcp_write(pcb,c->request,c->request_len,TCP_WRITE_FLAG_COPY)!=ERR_OK)return nt_fail(c);
    tcp_output(pcb);
    return ERR_OK;
}
static inline int nt_append(NativeTcp *c,unsigned *at,const char *s)
{
    while(*s){if(*at>=sizeof c->request-1)return 0;c->request[(*at)++]=*s++;}
    return 1;
}
static inline int nt_request(NativeTcp *c,const char *host,const char *path)
{
    unsigned at=0;c->request_len=0;
    if(!host||!*host||!path||path[0]!='/')return 0;
    if(!nt_append(c,&at,"GET "))return 0;
    for(const char *p=path;*p;p++){
        unsigned k=(unsigned char)*p;
        if(k<=32||k>126||at>=sizeof c->request-1)return 0;
        c->request[at++]=*p;
    }
    if(!nt_append(c,&at," HTTP/1.1\r\nHost: "))return 0;
    for(const char *p=host;*p;p++){
        unsigned k=(unsigned char)*p;
        if(!((k>='a'&&k<='z')||(k>='A'&&k<='Z')||(k>='0'&&k<='9')||k=='.'||k=='-')||
           at>=sizeof c->request-1)return 0;
        c->request[at++]=*p;
    }
    if(!nt_append(c,&at,"\r\nConnection: close\r\nIcy-MetaData: 0\r\nAccept: audio/mpeg\r\n\r\n"))return 0;
    c->request[at]=0;c->request_len=(uint16_t)at;return 1;
}
static inline int nt_start(NativeTcp *c,RadioIngest *ingest,const RadioRoute *route,
                           uint32_t remote,uint16_t local_port,const char *host,const char *path)
{
    if(c->pcb||!ingest||local_port<49153||!radio_next_hop(route,remote)||!nt_request(c,host,path))return 0;
    struct tcp_pcb *pcb=tcp_new();
    if(!pcb)return 0;
    ip4_addr_t local={lwip_htonl(route->local)},peer={lwip_htonl(remote)};
    if(tcp_bind(pcb,&local,local_port)!=ERR_OK){tcp_abort(pcb);return 0;}
    c->ingest=ingest;c->epoch=ri_begin(ingest);c->flow=(RadioFlow){remote,local_port,80};
    c->pcb=pcb;c->state=NT_CONNECT;c->eof=0;
    tcp_arg(pcb,c);tcp_recv(pcb,nt_recv);tcp_err(pcb,nt_error);
    if(tcp_connect(pcb,&peer,80,nt_connected)!=ERR_OK){nt_fail(c);return 0;}
    return 1;
}
#endif
