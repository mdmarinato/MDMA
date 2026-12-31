/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include "dns.h"
static RadioRoute route={0xc0000201u,0xffffff00u,0xc00002feu};
static RadioDns q;
static uint8_t msg[DNS_MAX];
static size_t n;
enum { SERVER=0xc0000235u, EPOCH=23, PORT=49153, ID=0x1234 };
static void put16(unsigned val){dns_put16(msg+n,(uint16_t)val);n+=2;}
static void pointer(unsigned off){put16(0xc000u|off);}
static unsigned label(const char *s){unsigned at=(unsigned)n;size_t len=strlen(s);msg[n++]=(uint8_t)len;memcpy(msg+n,s,len);n+=len;return at;}
static void rr(unsigned owner,unsigned type,unsigned len)
{pointer(owner);put16(type);put16(1);put16(0);put16(60);put16(len);}
static void ip(uint32_t a){put16(a>>16);put16(a&65535);}
static void reply(unsigned an,unsigned ar)
{
    n=dns_query(&q,&route,SERVER,PORT,ID,EPOCH,"Radio.Example",msg,sizeof msg);assert(n==31);
    assert(!strcmp(q.name,"radio.example")&&msg[12]==5&&!memcmp(msg+13,"radio",5));
    msg[2]=0x81;msg[3]=0x80;dns_put16(msg+6,an);dns_put16(msg+10,ar);
}
static int answer(void){uint32_t a=0xdeadbeefu;int ok=dns_answer(&q,&route,EPOCH,SERVER,53,PORT,msg,n,&a);assert(ok?a==0xcb007109u:a==0xdeadbeefu);return ok;}
static void packet_checks(void)
{
    uint8_t packet[DNS_MAX+28]={0};
    reply(1,0);rr(12,1,4);ip(0xcb007109u);
    packet[0]=0x45;packet[8]=64;packet[9]=17;
    dns_put16(packet+2,(uint16_t)(n+28));dns_put16(packet+6,0x4000);
    dns_put16(packet+12,SERVER>>16);dns_put16(packet+14,(uint16_t)SERVER);
    dns_put16(packet+16,route.local>>16);dns_put16(packet+18,(uint16_t)route.local);
    dns_put16(packet+10,(uint16_t)~dns_checksum_sum(packet,20,0));
    dns_put16(packet+20,53);dns_put16(packet+22,PORT);dns_put16(packet+24,(uint16_t)(n+8));
    memcpy(packet+28,msg,n);
    uint16_t c=(uint16_t)~dns_checksum_sum(packet+20,n+8,dns_checksum_sum(packet+12,8,17+n+8));
    dns_put16(packet+26,c?c:65535);
    uint32_t out=0;
    assert(dns_ipv4_answer(&q,&route,EPOCH,packet,n+28,&out)&&out==0xcb007109u);
    for(size_t i=0;i<n+28;i++)assert(!dns_ipv4_answer(&q,&route,EPOCH,packet,i,&out));
    packet[28]^=1;assert(!dns_ipv4_answer(&q,&route,EPOCH,packet,n+28,&out));packet[28]^=1;
    packet[7]=1;assert(!dns_ipv4_answer(&q,&route,EPOCH,packet,n+28,&out));packet[7]=0;
    packet[26]=packet[27]=0;assert(!dns_ipv4_answer(&q,&route,EPOCH,packet,n+28,&out));
}
int main(void)
{
    reply(1,0);rr(12,1,4);ip(0xcb007109u);assert(answer());
    size_t whole=n;
    for(size_t i=0;i<whole;i++){n=i;assert(!answer());}n=whole;
    msg[3]=0x83;assert(!answer());msg[3]=0x80;
    msg[2]|=2;assert(!answer());msg[2]&=~2u;
    msg[0]^=1;assert(!answer());msg[0]^=1;
    msg[13]='x';assert(!answer());msg[13]='r';
    uint32_t out=0;
    assert(!dns_answer(&q,&route,EPOCH+1,SERVER,53,PORT,msg,n,&out));
    assert(!dns_answer(&q,&route,EPOCH,SERVER+1,53,PORT,msg,n,&out));
    assert(!dns_answer(&q,&route,EPOCH,SERVER,54,PORT,msg,n,&out));
    assert(!dns_answer(&q,&route,EPOCH,SERVER,53,PORT+1,msg,n,&out));
    /* A answer for unrelated owner first, then CNAME to that owner. */
    reply(2,0);
    unsigned target=label("relay");pointer(18);put16(1);put16(1);put16(0);put16(60);put16(4);ip(0xcb007109u);
    rr(12,5,2);pointer(target);assert(answer());
    size_t last=n-2;msg[last+1]=12;assert(!answer()); /* alias loop */
    msg[last+1]=(uint8_t)last;assert(!answer()); /* self pointer */
    msg[last+1]=(uint8_t)target;assert(answer());
    reply(1,1);rr(12,5,2);pointer(18);rr(18,1,4);ip(0xcb007109u);assert(!answer()); /* additional not answer */
    reply(2,0);rr(12,1,4);ip(0xe0000001u);rr(12,1,4);ip(0xcb007109u);assert(answer());
    reply(1,0);rr(12,1,4);ip(0x7f000001u);assert(!answer());
    assert(!dns_query(&q,&route,SERVER,PORT,ID,EPOCH,"-foo.example",msg,sizeof msg));
    assert(!dns_query(&q,&route,SERVER,PORT,ID,EPOCH,"foo..example",msg,sizeof msg));
    assert(!dns_query(&q,&route,SERVER,PORT,ID,EPOCH,"foo\r.example",msg,sizeof msg));
    assert(!dns_query(&q,&route,SERVER,PORT,ID,EPOCH,"foo-.example",msg,sizeof msg));
    assert(!dns_query(&q,&route,SERVER,PORT,ID,EPOCH,"radio.example",msg,16));
    /* Deterministic malformed datagrams and truncation fuzz. */
    uint32_t seed=1;
    for(unsigned i=0;i<50000;i++){
        reply(1,0);rr(12,1,4);ip(0xcb007109u);
        seed=1664525u*seed+1013904223u;size_t k=seed%n;
        seed=1664525u*seed+1013904223u;msg[k]^=(uint8_t)(seed>>24);
        (void)dns_answer(&q,&route,EPOCH,SERVER,53,PORT,msg,n,&out);
    }
    packet_checks();
    puts("DNS: exact query/tuple/epoch, CNAME chain, truncated/invalid records, 50000 mutation cases passed");
}
