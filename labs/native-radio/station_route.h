/* SPDX-License-Identifier: GPL-3.0-only
 * Foreground station-route state machine on exact pinned Wi-Fi IP driver.
 * No hardware I/O, no DNS trust claim, no TLS start until READY. Caller
 * owns fresh association generation, authenticated TLS, and retirement of
 * TCP/PCM on failure. One frame per poll. */
#ifndef MDMA_RADIO_STATION_ROUTE_H
#define MDMA_RADIO_STATION_ROUTE_H
#include "link_adapter.h"
enum { SR_IDLE,SR_DNS_ARP,SR_DNS_WAIT,SR_REMOTE_ARP,SR_READY,SR_RENEW,SR_FAILED };
enum { SRE_NONE,SRE_LEASE,SRE_ARP,SRE_DNS_TIMEOUT,SRE_ROUTE,SRE_BUFFER,SRE_ISOLATED };
enum { SR_DNS_RETRY_MS=1000,SR_DNS_RETRIES=3 };
typedef struct {
    RadioLink link;
    RadioDns dns;
    RadioFlow flow;
    uint32_t epoch,association,dns_sent;
    unsigned state,error,dns_attempts;
} RadioStation;
static inline int sr_fail(RadioStation *s,unsigned error)
{
    s->state=SR_FAILED;s->error=error;s->link.epoch=0;s->flow.remote=0;
    return -1;
}
static inline int sr_stop(RadioStation *s,uint32_t epoch)
{
    if(!s||!epoch||s->epoch!=epoch)return 0;
    memset(s,0,sizeof *s);return 1;
}
static inline int sr_check(RadioStation *s,const struct wifi_ip *w,uint32_t epoch,uint32_t association)
{
    if(!s||!epoch||s->epoch!=epoch||s->state==SR_IDLE||s->state==SR_FAILED)return 0;
    if(s->association!=association||!rl_check(&s->link,w,epoch)){sr_fail(s,SRE_LEASE);return 0;}
    return 1;
}
/* dns_id/ports must come from qualified caller entropy; this routine does
 * not generate entropy or claim the DNS reply is authenticated. */
static inline int sr_begin(RadioStation *s,const struct wifi_ip *w,uint32_t epoch,uint32_t association,
        int trusted_entropy,uint16_t dns_id,uint16_t dns_port,uint16_t tcp_port,const char *host)
{
    if(!s||!w||!epoch||!association||!trusted_entropy||
       dns_port<49153||tcp_port<49153||dns_port==tcp_port||
       (s->state!=SR_IDLE&&s->state!=SR_FAILED))return 0;
    memset(s,0,sizeof *s);
#ifdef MDMA_NATIVE_ISOLATED_BENCH
    RadioRoute isolated={w->ip,w->netmask,w->gw};
    if(!radio_isolated_peer(&isolated,w->dns))return 0;
#endif
    if(!rl_bind(&s->link,w,w->dns,epoch))return 0;
    uint8_t query[DNS_MAX];
    if(!dns_query(&s->dns,&s->link.route,w->dns,dns_port,dns_id,epoch,host,query,sizeof query)){
        memset(s,0,sizeof *s);return 0;
    }
    s->epoch=epoch;s->association=association;s->flow.local_port=tcp_port;
    s->flow.remote_port=443;s->state=SR_DNS_ARP;return 1;
}
/* One bounded ARP or UDP frame per foreground poll. Exact Wi-Fi output
 * through the upstream builder; caller appends six WDMA bytes on target.
 * Return 0 waiting/ready, -1 failure, positive length to transmit. */
static inline int sr_poll(RadioStation *s,struct wifi_ip *w,uint32_t epoch,uint32_t association,
        uint32_t now,uint8_t *frame,size_t cap)
{
    if(!s||s->epoch!=epoch||s->state==SR_IDLE)return 0;
    if(!sr_check(s,w,epoch,association))return -1;
    if(!frame||cap<60)return sr_fail(s,SRE_BUFFER);
    if(s->state==SR_READY&&!rl_ready(&s->link,w,epoch,now))s->state=SR_RENEW;
    if(s->state==SR_READY){
#ifdef MDMA_NATIVE_EARLY_ARP_LAB
        /* At most one optional refresh frame; existing valid route
         * remains usable while waiting, until original hard expiry. */
        return rl_probe(&s->link,w,epoch,now,frame,cap);
#else
        return 0;
#endif
    }
    if(s->state==SR_DNS_WAIT){
        if(now-s->dns_sent<SR_DNS_RETRY_MS)return 0;
        if(s->dns_attempts>=SR_DNS_RETRIES)return sr_fail(s,SRE_DNS_TIMEOUT);
        s->state=SR_DNS_ARP;
    }
    if(!rl_ready(&s->link,w,epoch,now)){
        int n=rl_probe(&s->link,w,epoch,now,frame,cap);
        if(n<0)return sr_fail(s,SRE_ARP);
        return n;
    }
    if(s->state==SR_DNS_ARP){
        uint8_t query[DNS_MAX];size_t n=dns_query(&s->dns,&s->link.route,s->dns.server,
                        s->dns.port,s->dns.id,epoch,s->dns.name,query,sizeof query);
        if(!n||cap<60+n)return sr_fail(s,SRE_BUFFER);
        size_t len=rl_dns_send(&s->link,w,&s->dns,epoch,now,query,n,frame,cap);
        if(!len)return sr_fail(s,SRE_ROUTE);
        s->dns_sent=now;++s->dns_attempts;s->state=SR_DNS_WAIT;
        return (int)len;
    }
    if(s->state==SR_REMOTE_ARP||s->state==SR_RENEW){s->state=SR_READY;return 0;}
    return sr_fail(s,SRE_ROUTE);
}
/* Decrypted, integrity-checked station frames only. Returns 1 for a
 * matching ARP/DNS response, 0 for unrelated/stale/malformed. */
static inline int sr_receive_control(RadioStation *s,const struct wifi_ip *w,uint32_t epoch,
        uint32_t association,uint32_t now,const uint8_t *frame,size_t n)
{
    if(!sr_check(s,w,epoch,association))return 0;
    if(s->state==SR_DNS_WAIT){
        uint32_t remote=0;
        if(!rl_dns_receive(&s->link,w,&s->dns,epoch,now,frame,n,&remote))return 0;
#ifdef MDMA_NATIVE_ISOLATED_BENCH
        if(!radio_isolated_peer(&s->link.route,remote)){sr_fail(s,SRE_ISOLATED);return 0;}
#endif
        if(!rl_bind(&s->link,w,remote,epoch)){sr_fail(s,SRE_ROUTE);return 0;}
        s->flow.remote=remote;s->state=SR_REMOTE_ARP;return 1;
    }
    if(s->state==SR_DNS_ARP||s->state==SR_REMOTE_ARP||s->state==SR_RENEW
#ifdef MDMA_NATIVE_EARLY_ARP_LAB
       ||(s->state==SR_READY&&s->link.probes)
#endif
      )
        return rl_arp_reply(&s->link,w,epoch,now,frame,n);
    return 0;
}
static inline int sr_ready(RadioStation *s,const struct wifi_ip *w,uint32_t epoch,uint32_t association,uint32_t now)
{
    if(!sr_check(s,w,epoch,association)||s->state!=SR_READY)return 0;
    if(!rl_ready(&s->link,w,epoch,now)){s->state=SR_RENEW;return 0;}
    return 1;
}
static inline size_t sr_send_tcp(RadioStation *s,struct wifi_ip *w,uint32_t epoch,uint32_t association,
        uint32_t now,const uint8_t *ip,size_t n,uint8_t *frame,size_t cap)
{
    return sr_ready(s,w,epoch,association,now)?
        rl_tcp_send(&s->link,w,&s->flow,epoch,now,ip,n,frame,cap):0;
}
static inline const uint8_t *sr_receive_tcp(RadioStation *s,const struct wifi_ip *w,uint32_t epoch,
        uint32_t association,uint32_t now,const uint8_t *frame,size_t n,size_t *ip_n)
{
    return sr_ready(s,w,epoch,association,now)?
        rl_tcp_receive(&s->link,w,&s->flow,epoch,now,frame,n,ip_n):0;
}
#endif
