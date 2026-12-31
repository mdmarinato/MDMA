/* SPDX-License-Identifier: GPL-3.0-only
 * Host qualification seam: include AFTER the exact pinned wifi_ip.c
 * just as MDMA's unity driver does. No hardware calls or production flag.
 * This is next-hop validation, not authentication of ARP or a DNS server. */
#ifndef MDMA_RADIO_LINK_ADAPTER_H
#define MDMA_RADIO_LINK_ADAPTER_H
#include "dns.h"
enum { RL_NONE,RL_WAIT,RL_READY,RL_TIMEOUT };
enum { RL_PROBE_MS=1000,RL_MAX_PROBES=3,RL_TTL_MS=30000,RL_IP_MAX=544 };
#ifdef MDMA_NATIVE_EARLY_ARP_LAB
#ifndef MDMA_NATIVE_ONLY_LAB
#error Early ARP refresh requires native-only lab
#endif
enum { RL_REFRESH_MS=RL_TTL_MS-RL_MAX_PROBES*RL_PROBE_MS };
#endif
typedef struct {
    RadioRoute route;
    uint32_t epoch,dest,hop,dns,sent,learned;
    unsigned state,probes;
    uint8_t station[6],bssid[6],peer[6];
} RadioLink;
static inline int rl_mac(const uint8_t *m)
{
    unsigned any=0;for(unsigned i=0;i<6;i++)any|=m[i];
    return any&&!(m[0]&1);
}
static inline int rl_bind(RadioLink *l,const struct wifi_ip *w,uint32_t dest,uint32_t epoch)
{
    if(!l||!w)return 0;
    memset(l,0,sizeof *l);
    RadioRoute route={w->ip,w->netmask,w->gw};
    uint32_t hop=radio_next_hop(&route,dest);
    if(!hop||!epoch||w->dhcp_state!=WIFI_IP_DHCP_BOUND||w->ap||!w->protect||
       !rl_mac(w->mac)||!rl_mac(w->bssid))return 0;
    l->route=route;l->epoch=epoch;l->dest=dest;l->hop=hop;l->dns=w->dns;
    memcpy(l->station,w->mac,6);memcpy(l->bssid,w->bssid,6);return 1;
}
static inline int rl_live(const RadioLink *l,const struct wifi_ip *w,uint32_t epoch)
{
    return l&&w&&epoch&&epoch==l->epoch&&w->dhcp_state==WIFI_IP_DHCP_BOUND&&
        !w->ap&&w->protect&&w->ip==l->route.local&&w->netmask==l->route.mask&&
        w->gw==l->route.gateway&&w->dns==l->dns&&!memcmp(w->mac,l->station,6)&&!memcmp(w->bssid,l->bssid,6);
}
/* Observed lease/link change invalidates this generation permanently.
 * A callback carrying a stale epoch cannot invalidate the new link. */
static inline int rl_check(RadioLink *l,const struct wifi_ip *w,uint32_t epoch)
{
    if(!l||!epoch||epoch!=l->epoch)return 0;
    if(rl_live(l,w,epoch))return 1;
    l->epoch=0;l->state=RL_NONE;memset(l->peer,0,6);return 0;
}
static inline int rl_ready(RadioLink *l,const struct wifi_ip *w,uint32_t epoch,uint32_t now)
{
    if(!rl_check(l,w,epoch))return 0;
    if(l->state==RL_READY&&now-l->learned>=RL_TTL_MS){l->state=RL_NONE;l->probes=0;memset(l->peer,0,6);}
    return l->state==RL_READY;
}
/* Returns frame length, 0 = waiting/no frame required, -1 = invalid or
 * timed out. Exact next-hop broadcast ARP, never fall back to AP BSSID.
 * Caller supplies at least 60 bytes and sends through existing driver. */
static inline int rl_probe(RadioLink *l,struct wifi_ip *w,uint32_t epoch,uint32_t now,uint8_t *frame,size_t cap)
{
    if(!rl_check(l,w,epoch)||!frame||cap<60||l->state==RL_TIMEOUT)return -1;
#ifdef MDMA_NATIVE_EARLY_ARP_LAB
    int refresh=rl_ready(l,w,epoch,now);
    if(refresh&&(now-l->learned<RL_REFRESH_MS||l->probes>=RL_MAX_PROBES||
       (l->probes&&now-l->sent<RL_PROBE_MS)))return 0;
#else
    if(rl_ready(l,w,epoch,now))return 0;
#endif
    if(l->state==RL_WAIT&&now-l->sent<RL_PROBE_MS)return 0;
    if(l->probes>=RL_MAX_PROBES){l->state=RL_TIMEOUT;return -1;}
    const uint8_t broadcast[6]={255,255,255,255,255,255};
    uint32_t off=build_80211_data_hdr(w,broadcast,0x0806u,frame);
    uint8_t *a=frame+off;memset(a,0,28);
    wip_write_u16_be(a,1);wip_write_u16_be(a+2,0x0800u);a[4]=6;a[5]=4;wip_write_u16_be(a+6,1);
    memcpy(a+8,l->station,6);wip_write_u32_be(a+14,l->route.local);wip_write_u32_be(a+24,l->hop);
    l->sent=now;
#ifdef MDMA_NATIVE_EARLY_ARP_LAB
    if(!refresh)l->state=RL_WAIT;
#else
    l->state=RL_WAIT;
#endif
    ++l->probes;return (int)(off+28);
}
/* Input is a decrypted, integrity-checked unicast frame from the station
 * driver. Require FromDS, no fragmentation, exact receiver/BSSID, normal
 * data or QoS data, no HT-control field. MAC/LLC validation precedes IP. */
static inline size_t rl_header(const RadioLink *l,const uint8_t *f,size_t n,uint16_t ether)
{
    if(!l||!f||n<32||(f[0]!=0x08&&f[0]!=0x88)||
       (f[1]&0x87u)!=2u||(f[22]&15u)||memcmp(f+4,l->station,6)||memcmp(f+10,l->bssid,6))return 0;
    size_t h=(f[0]&0x80u)?26u:24u;
    if(n<h+8||memcmp(f+h,"\xaa\xaa\x03\0\0\0",6)||radio_be16(f+h+6)!=ether)return 0;
    /* A-MSDU is not this single LLC payload. */
    if(h==26&&(f[24]&0x80u))return 0;
    return h+8;
}
/* Accept only reply to our currently pending question, not unsolicited
 * cache updates or ARP requests. Never touch upstream generic ARP table. */
static inline int rl_arp_reply(RadioLink *l,const struct wifi_ip *w,uint32_t epoch,uint32_t now,const uint8_t *f,size_t n)
{
#ifdef MDMA_NATIVE_EARLY_ARP_LAB
    if(!rl_check(l,w,epoch))return 0;
    int refresh=l->state==RL_READY;
    if(refresh&&(!l->probes||now-l->learned>=RL_TTL_MS))return 0;
    if((!refresh&&l->state!=RL_WAIT)||now-l->sent>=RL_PROBE_MS)return 0;
#else
    if(!rl_check(l,w,epoch)||l->state!=RL_WAIT||now-l->sent>=RL_PROBE_MS)return 0;
#endif
    size_t h=rl_header(l,f,n,0x0806u);if(!h||n-h<28)return 0;
    const uint8_t *a=f+h;
    if(radio_be16(a)!=1||radio_be16(a+2)!=0x0800u||a[4]!=6||a[5]!=4||
       radio_be16(a+6)!=2||radio_be32(a+14)!=l->hop||radio_be32(a+24)!=l->route.local||
       !rl_mac(a+8)||memcmp(a+8,f+16,6)||memcmp(a+18,l->station,6))return 0;
#ifdef MDMA_NATIVE_EARLY_ARP_LAB
    /* Keep the same unexpired next-hop identity. A changed next hop
     * is handled by the existing hard-expiry path, never by an early
     * reply. No unsolicited learning and no extension without reply. */
    if(refresh&&memcmp(a+8,l->peer,6))return 0;
    l->probes=0;
#endif
    memcpy(l->peer,a+8,6);l->learned=now;l->state=RL_READY;return 1;
}
/* Use actual pinned Wi-Fi UDP frame builder with the known next-hop MAC.
 * Repair its intentionally omitted UDP checksum for this DNS datagram. */
static inline size_t rl_dns_send(RadioLink *l,struct wifi_ip *w,const RadioDns *q,
        uint32_t epoch,uint32_t now,const uint8_t *payload,size_t n,uint8_t *frame,size_t cap)
{
    if(!l||!q||q->server!=l->dest||q->server!=l->dns||q->epoch!=epoch||q->port<49153||!payload||n<12||
       n>DNS_MAX||cap<60+n||!frame||!rl_ready(l,w,epoch,now)||radio_be16(payload)!=q->id)return 0;
    uint32_t len=wifi_ip_reply_udp(w,l->peer,l->dest,q->port,53,payload,(uint32_t)n,frame);
    uint8_t *ip=frame+32,*udp=ip+20;
    uint16_t checksum=(uint16_t)~dns_checksum_sum(udp,n+8,dns_checksum_sum(ip+12,8,17+n+8));
    wip_write_u16_be(udp+6,checksum?checksum:65535);
    return len;
}
static inline int rl_dns_receive(RadioLink *l,const struct wifi_ip *w,const RadioDns *q,
        uint32_t epoch,uint32_t now,const uint8_t *frame,size_t n,uint32_t *out)
{
    if(!q||!rl_ready(l,w,epoch,now)||(q->server!=l->dest||q->server!=l->dns))return 0;
    size_t h=rl_header(l,frame,n,0x0800u);
    if(!h||memcmp(frame+16,l->peer,6))return 0;
    return dns_ipv4_answer(q,&l->route,epoch,frame+h,n-h,out);
}
/* Encapsulate only an exact outbound TCP tuple. lwIP provides TCP checksum
 * and state; the driver bounded frame is sized before the header is built. */
static inline size_t rl_tcp_send(RadioLink *l,struct wifi_ip *w,const RadioFlow *flow,
        uint32_t epoch,uint32_t now,const uint8_t *ip,size_t n,uint8_t *frame,size_t cap)
{
    if(!flow||!ip||!frame||!rl_ready(l,w,epoch,now)||flow->remote!=l->dest||
       n<40||n>RL_IP_MAX||cap<32+n||ip[0]!=0x45||ip[9]!=6||radio_be16(ip+2)!=n||
       (radio_be16(ip+6)&0xbfffu)||radio_be32(ip+12)!=l->route.local||
       radio_be32(ip+16)!=flow->remote||flow->local_port<49153||!flow->remote_port||
       (ip[32]>>4)<5||20u+(ip[32]>>4)*4u>n||
       radio_be16(ip+20)!=flow->local_port||radio_be16(ip+22)!=flow->remote_port)return 0;
    unsigned h=build_80211_data_hdr(w,l->peer,0x0800u,frame);
    memcpy(frame+h,ip,n);return h+n;
}
static inline const uint8_t *rl_tcp_receive(RadioLink *l,const struct wifi_ip *w,const RadioFlow *flow,
        uint32_t epoch,uint32_t now,const uint8_t *frame,size_t n,size_t *ip_n)
{
    if(!flow||!ip_n||!rl_ready(l,w,epoch,now)||flow->remote!=l->dest)return 0;
    size_t h=rl_header(l,frame,n,0x0800u);
    if(!h||memcmp(frame+16,l->peer,6)||radio_classify(&l->route,flow,0,frame+h,n-h)!=RADIO_OUTBOUND)return 0;
    *ip_n=radio_be16(frame+h+2);return frame+h;
}
#endif
