/* SPDX-License-Identifier: GPL-3.0-only
 * Standalone IPv4 routing/demultiplex policy, addresses in host-order
 * big-endian numerical representation (0xc0a80101 = 192.168.1.1).
 * Does not transmit, resolve ARP or authenticate TCP; lwIP must do TCP
 * state/sequence/checksum checks after this prefilter. */
#ifndef NATIVE_RADIO_ROUTE_H
#define NATIVE_RADIO_ROUTE_H
#include <stdint.h>
#include <stddef.h>

typedef struct { uint32_t local, mask, gateway; } RadioRoute;
typedef struct { uint32_t remote; uint16_t local_port, remote_port; } RadioFlow;
enum { RADIO_DROP=0, RADIO_HUB=1, RADIO_OUTBOUND=2 };
static inline int radio_unicast(uint32_t ip)
{
    return (ip>>24)>0 && (ip>>24)<224 && (ip>>24)!=127 && (ip&0xffff0000u)!=0xa9fe0000u;
}
static inline int radio_host(const RadioRoute *r,uint32_t ip)
{
    uint32_t part=ip&~r->mask;
    return radio_unicast(ip) && part && part!=~r->mask;
}
static inline uint32_t radio_next_hop(const RadioRoute *r,uint32_t dest)
{
    if(!r || !r->mask || !~r->mask ||
       ((~r->mask)&((~r->mask)+1u)) || !radio_host(r,r->local) ||
       !radio_unicast(dest) || dest==r->local) return 0;
    if(!((dest^r->local)&r->mask)) return radio_host(r,dest)?dest:0;
    if(!radio_host(r,r->gateway) || r->gateway==r->local ||
       ((r->gateway^r->local)&r->mask)) return 0;
    return r->gateway;
}
static inline int radio_private(uint32_t ip)
{
    return (ip&0xff000000u)==0x0a000000u||
           (ip&0xfff00000u)==0xac100000u||
           (ip&0xffff0000u)==0xc0a80000u;
}
static inline int radio_isolated_peer(const RadioRoute *r,uint32_t ip)
{return r&&radio_private(r->local)&&radio_private(ip)&&radio_next_hop(r,ip)==ip;}
static inline uint16_t radio_be16(const uint8_t *p)
{ return (uint16_t)((p[0]<<8)|p[1]); }
static inline uint32_t radio_be32(const uint8_t *p)
{ return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3]; }
static inline int radio_classify(const RadioRoute *r,const RadioFlow *flow,
                                int hub_open,const uint8_t *ip,size_t n)
{
    if(!r || !ip || n<40 || ip[0]!=0x45 || ip[9]!=6 ||
       (radio_be16(ip+6)&0xbfffu)) return RADIO_DROP;
    unsigned total=radio_be16(ip+2),tcp_h=(ip[32]>>4)*4u;
    if(total>n || total>576 || tcp_h<20 || 20+tcp_h>total ||
       radio_be32(ip+16)!=r->local) return RADIO_DROP;
    uint32_t src=radio_be32(ip+12);
    uint16_t sp=radio_be16(ip+20),dp=radio_be16(ip+22);
    if(!sp || !dp || !radio_unicast(src) || src==r->local) return RADIO_DROP;
    if(hub_open && dp==80 && !((src^r->local)&r->mask) && radio_host(r,src))
        return RADIO_HUB;
    if(flow && flow->local_port>=49153 && flow->remote_port &&
       src==flow->remote && sp==flow->remote_port && dp==flow->local_port &&
       radio_next_hop(r,src)) return RADIO_OUTBOUND;
    return RADIO_DROP;
}
#endif
