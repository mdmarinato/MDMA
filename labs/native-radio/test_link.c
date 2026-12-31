/* SPDX-License-Identifier: GPL-3.0-only
 * Compile exact pinned radio driver IP source in this host test only. */
#include <assert.h>
#include <stdio.h>
#include "wifi_ip.c"
#include "link_adapter.h"
static const uint8_t sta[6]={2,1,2,3,4,5},ap[6]={2,6,7,8,9,10},gw[6]={2,11,12,13,14,15},spoof[6]={2,16,17,18,19,20};
enum { LOCAL=0xc0000201u,GATEWAY=0xc00002feu,REMOTE=0xcb007109u };
static struct wifi_ip w;
static RadioLink link;
static uint8_t frame[600];
static size_t fromds(uint16_t eth,const uint8_t *peer,int qos)
{
    memset(frame,0,sizeof frame);frame[0]=(uint8_t)(qos?0x88:0x08);frame[1]=2;
    memcpy(frame+4,sta,6);memcpy(frame+10,ap,6);memcpy(frame+16,peer,6);
    size_t h=qos?26:24;memcpy(frame+h,"\xaa\xaa\x03\0\0\0",6);wip_write_u16_be(frame+h+6,eth);return h+8;
}
static size_t arp_reply(uint32_t sender,int qos)
{
    size_t off=fromds(0x0806,gw,qos);uint8_t *a=frame+off;
    wip_write_u16_be(a,1);wip_write_u16_be(a+2,0x0800);a[4]=6;a[5]=4;wip_write_u16_be(a+6,2);
    memcpy(a+8,gw,6);wip_write_u32_be(a+14,sender);memcpy(a+18,sta,6);wip_write_u32_be(a+24,LOCAL);return off+28;
}
int main(void)
{
    wifi_ip_init(&w,sta,ap,0);w.ip=LOCAL;w.netmask=0xffffff00;w.gw=GATEWAY;w.dns=REMOTE;w.protect=1;
    assert(!rl_bind(&link,&w,REMOTE,1));w.dhcp_state=WIFI_IP_DHCP_BOUND;
    assert(rl_bind(&link,&w,REMOTE,1)&&link.hop==GATEWAY);
    /* Generic driver cache intentionally poisoned; no fallback to it. */
    wifi_ip_arp_learn(&w,GATEWAY,spoof);
    assert(rl_probe(&link,&w,1,UINT32_MAX-100,frame,sizeof frame)==60);
    assert(frame[1]==0x41&&!memcmp(frame+4,ap,6)&&!memcmp(frame+10,sta,6)&&frame[16]==255);
    assert(radio_be32(frame+56)==GATEWAY&&radio_be32(frame+46)==LOCAL);
    assert(rl_probe(&link,&w,1,10,frame,sizeof frame)==0);
    size_t n=arp_reply(REMOTE,0);assert(!rl_arp_reply(&link,&w,1,11,frame,n));
    n=arp_reply(GATEWAY,1);frame[24]=128;assert(!rl_arp_reply(&link,&w,1,11,frame,n));frame[24]=0;
    frame[16]^=1;assert(!rl_arp_reply(&link,&w,1,11,frame,n));frame[16]^=1;
    assert(!rl_arp_reply(&link,&w,2,11,frame,n));
    assert(rl_arp_reply(&link,&w,1,11,frame,n)&&!memcmp(link.peer,gw,6));
    assert(!rl_arp_reply(&link,&w,1,12,frame,n));
    uint8_t query[DNS_MAX];RadioDns q;
    size_t qn=dns_query(&q,&link.route,w.dns,49153,0x1234,1,"radio.example",query,sizeof query);assert(qn);
    n=rl_dns_send(&link,&w,&q,1,12,query,qn,frame,sizeof frame);
    assert(n==60+qn&&!memcmp(frame+16,gw,6)&&radio_be32(frame+48)==REMOTE);
    assert(dns_checksum_sum(frame+32,20,0)==65535);
    assert(dns_checksum_sum(frame+52,qn+8,dns_checksum_sum(frame+44,8,17+qn+8))==65535);
    /* Incoming DNS reply using exact route + checksum + identity. */
    uint8_t reply[DNS_MAX];memcpy(reply,query,qn);reply[2]=0x81;reply[3]=0x80;reply[7]=1;
    uint8_t answer[]={0xc0,12,0,1,0,1,0,0,0,60,0,4,203,0,113,10};
    memcpy(reply+qn,answer,sizeof answer);size_t len=qn+sizeof answer;
    n=fromds(0x0800,gw,0);uint8_t *ip=frame+n,*udp=ip+20;ip[0]=0x45;ip[9]=17;ip[8]=64;
    wip_write_u16_be(ip+2,(uint16_t)(len+28));wip_write_u32_be(ip+12,REMOTE);wip_write_u32_be(ip+16,LOCAL);
    wip_write_u16_be(ip+10,(uint16_t)~dns_checksum_sum(ip,20,0));
    wip_write_u16_be(udp,53);wip_write_u16_be(udp+2,49153);wip_write_u16_be(udp+4,(uint16_t)(len+8));
    memcpy(udp+8,reply,len);
    wip_write_u16_be(udp+6,(uint16_t)~dns_checksum_sum(udp,len+8,dns_checksum_sum(ip+12,8,17+len+8)));
    uint32_t out=0;n+=len+28;
    assert(rl_dns_receive(&link,&w,&q,1,13,frame,n,&out)&&out==0xcb00710au);
    frame[16]^=1;assert(!rl_dns_receive(&link,&w,&q,1,13,frame,n,&out));frame[16]^=1;
    RadioFlow flow={REMOTE,49154,80};uint8_t tcp[40]={0x45};
    tcp[9]=6;wip_write_u16_be(tcp+2,40);wip_write_u32_be(tcp+12,LOCAL);wip_write_u32_be(tcp+16,REMOTE);
    wip_write_u16_be(tcp+20,49154);wip_write_u16_be(tcp+22,80);tcp[32]=0x50;
    assert(rl_tcp_send(&link,&w,&flow,1,14,tcp,sizeof tcp,frame,sizeof frame)==72);
    assert(!memcmp(frame+16,gw,6)&&!memcmp(frame+32,tcp,40));
    n=fromds(0x0800,gw,1);memcpy(frame+n,tcp,40);
    wip_write_u32_be(frame+n+12,REMOTE);wip_write_u32_be(frame+n+16,LOCAL);
    wip_write_u16_be(frame+n+20,80);wip_write_u16_be(frame+n+22,49154);
    size_t delivered=0;assert(rl_tcp_receive(&link,&w,&flow,1,14,frame,n+40,&delivered)==frame+n&&delivered==40);
    wip_write_u16_be(frame+n+22,80);assert(!rl_tcp_receive(&link,&w,&flow,1,14,frame,n+40,&delivered));
    assert(!rl_ready(&link,&w,1,30011));
    assert(rl_probe(&link,&w,1,30011,frame,sizeof frame)==60);
    assert(rl_probe(&link,&w,1,31011,frame,sizeof frame)==60);
    assert(rl_probe(&link,&w,1,32011,frame,sizeof frame)==60);
    assert(rl_probe(&link,&w,1,33011,frame,sizeof frame)==-1);
    assert(rl_bind(&link,&w,0xc0000202u,2)&&link.hop==0xc0000202u);
    assert(rl_probe(&link,&w,2,1,frame,sizeof frame)==60);
    assert(!rl_ready(&link,&w,1,2)&&link.epoch==2); /* stale epoch must not cancel */
    w.gw=0;assert(!rl_ready(&link,&w,2,3));w.gw=GATEWAY;
    assert(!rl_ready(&link,&w,2,4)&&!link.epoch&&rl_probe(&link,&w,2,4,frame,sizeof frame)==-1);
    puts("Pinned Wi-Fi IP driver: exact next-hop ARP, DNS and TCP framing/identity, timeout and lease change passed");
}
