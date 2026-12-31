/* SPDX-License-Identifier: GPL-3.0-only
 * Bounded IPv4 DNS query/reply qualification. Classic UDP, no EDNS,
 * no cache, TCP fallback or DNSSEC. DNS is not server authentication.
 * The transport must supply an unpredictable ID and ephemeral port,
 * enforce timeout and discard responses outside the exact active tuple. */
#ifndef MDMA_RADIO_DNS_H
#define MDMA_RADIO_DNS_H
#include "route.h"
#include <string.h>
enum { DNS_MAX=512,DNS_NAME=254,DNS_RRS=32,DNS_CHAIN=8 };
typedef struct {
    uint32_t server,epoch;
    uint16_t id,port;
    char name[DNS_NAME];
} RadioDns;
static inline int dns_equal(const char *a,const char *b)
{while(*a&&*a==*b){++a;++b;}return *a==*b;}
static inline void dns_copy(char *out,const char *in)
{while((*out++=*in++)){}}
static inline void dns_put16(uint8_t *p,uint16_t x){p[0]=(uint8_t)(x>>8);p[1]=(uint8_t)x;}
static inline unsigned dns_lower(unsigned c){return c>='A'&&c<='Z'?c+32:c;}
static inline int dns_char(unsigned c)
{return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-';}
/* Validate and canonicalize ASCII host name; no search suffix, no IDNA
 * mapping. Caller may provide an already encoded punycode host name. */
static inline size_t dns_query(RadioDns *q,const RadioRoute *route,uint32_t server,
        uint16_t port,uint16_t id,uint32_t epoch,const char *name,uint8_t *out,size_t cap)
{
    if(!q||!name||!out||!epoch||port<49153||!radio_next_hop(route,server)||cap<17)return 0;
    RadioDns next={.server=server,.epoch=epoch,.id=id,.port=port};
    size_t n=0,at=12,label=12,len=0;memset(out,0,12);
    dns_put16(out,id);out[2]=1;out[5]=1;
    for(const unsigned char *s=(const unsigned char *)name;;s++){
        unsigned c=*s;
        if(!c||c=='.'){
            if(!len||out[label+1]=='-'||out[at]=='-')return 0;
            out[label]=(uint8_t)len;
            if(!c)break;
            if(n>=DNS_NAME-1||at+1>=cap)return 0;
            next.name[n++]='.';label=++at;len=0;
        }else{
            if(!dns_char(c)||len==63||n>=DNS_NAME-1||at+1>=cap)return 0;
            next.name[n++]=(char)dns_lower(c);out[++at]=(uint8_t)dns_lower(c);++len;
        }
    }
    if(at+5>cap||at+5>DNS_MAX)return 0;
    out[++at]=0;dns_put16(out+at+1,1);dns_put16(out+at+3,1);
    *q=next;return at+5;
}
/* Decode a compressed name, including strict backward-only pointers and
 * a hop cap. Return the original encoded field's end, not pointer target.
 * Only host labels needed by this A/CNAME resolver are accepted. */
static inline int dns_name(const uint8_t *p,size_t n,size_t *pos,char out[DNS_NAME])
{
    size_t at=*pos,end=0,w=0;unsigned hops=0;
    while(at<n){
        unsigned len=p[at++];
        if((len&0xc0)==0xc0){
            if(at>=n||++hops>16)return 0;
            size_t dest=((len&63u)<<8)|p[at++];
            if(dest<12||dest>=at-2)return 0;
            if(!end)end=at;
            at=dest;continue;
        }
        if(len>63||len>n-at)return 0;
        if(!len){out[w]=0;*pos=end?end:at;return 1;}
        if(w){if(w==DNS_NAME-1)return 0;out[w++]='.';}
        if(w+len>=DNS_NAME||p[at]=='-'||p[at+len-1]=='-')return 0;
        while(len--){unsigned c=p[at++];if(!dns_char(c))return 0;out[w++]=(char)dns_lower(c);}
    }
    return 0;
}
typedef struct { unsigned type,klass;size_t data,end; } DnsRR;
static inline int dns_rr(const uint8_t *p,size_t n,size_t *at,char owner[DNS_NAME],DnsRR *r)
{
    if(!dns_name(p,n,at,owner)||n-*at<10)return 0;
    r->type=radio_be16(p+*at);r->klass=radio_be16(p+*at+2);
    size_t length=radio_be16(p+*at+8);r->data=*at+10;
    if(length>n-r->data)return 0;
    r->end=r->data+length;*at=r->end;return 1;
}
/* Reply must match active epoch, DNS server, source 53 and destination
 * port. Return one routed A record only from the answer section, following
 * bounded CNAME chain regardless of record order. Failure leaves *ip alone. */
static inline int dns_answer(const RadioDns *q,const RadioRoute *route,
        uint32_t epoch,uint32_t server,uint16_t sp,uint16_t dp,const uint8_t *p,size_t n,uint32_t *ip)
{
    if(!q||!q->epoch||q->epoch!=epoch||server!=q->server||sp!=53||dp!=q->port||
       !p||!ip||n<12||n>DNS_MAX||radio_be16(p)!=q->id||!radio_next_hop(route,server))return 0;
    unsigned flags=radio_be16(p+2),an=radio_be16(p+6),ns=radio_be16(p+8),ar=radio_be16(p+10);
    if((flags&0xfacf)!=0x8080||radio_be16(p+4)!=1||!an||an+ns+ar>DNS_RRS)return 0;
    char name[DNS_NAME],owner[DNS_NAME],alias[DNS_NAME];
    size_t at=12;DnsRR rr;
    if(!dns_name(p,n,&at,name)||!dns_equal(name,q->name)||n-at<4||
        radio_be16(p+at)!=1||radio_be16(p+at+2)!=1)return 0;
    const size_t start=at+4;at=start;
    /* Validate record framing, including every answer CNAME's exact
     * RDATA boundary, before accepting any candidate. */
    for(unsigned i=0;i<an+ns+ar;i++){
        if(!dns_rr(p,n,&at,owner,&rr))return 0;
        if(i<an&&rr.klass==1){
            if(rr.type==1&&rr.end-rr.data!=4)return 0;
            if(rr.type==5){size_t a=rr.data;if(!dns_name(p,n,&a,alias)||!*alias||a!=rr.end)return 0;}
        }
    }
    if(at!=n)return 0;
    for(unsigned hop=0;hop<=DNS_CHAIN;hop++){
        at=start;unsigned aliases=0,addresses=0;uint32_t candidate=0;
        for(unsigned i=0;i<an;i++){
            if(!dns_rr(p,n,&at,owner,&rr))return 0;
            if(rr.klass!=1||!dns_equal(owner,name))continue;
            if(rr.type==5){
                if(++aliases>1)return 0;
                size_t a=rr.data;if(!dns_name(p,n,&a,alias))return 0;
            }else if(rr.type==1){
                ++addresses;uint32_t addr=radio_be32(p+rr.data);
                if(!candidate&&radio_next_hop(route,addr))candidate=addr;
            }
        }
        if(aliases){if(addresses||dns_equal(name,alias)||hop==DNS_CHAIN)return 0;dns_copy(name,alias);continue;}
        if(!candidate)return 0;
        *ip=candidate;return 1;
    }
    return 0;
}
/* Strict prefilter for a raw IPv4 datagram from the station's receive
 * seam. Reject options, fragments, broadcast and invalid checksums.
 * UDP checksum is mandatory for this lab (IPv4 permits omission, but
 * this resolver intentionally rejects it). Link/BSSID/MAC validation
 * remains the driver's responsibility. */
static inline uint32_t dns_checksum_sum(const uint8_t *p,size_t n,uint32_t sum)
{
    while(n>=2){sum+=radio_be16(p);p+=2;n-=2;}
    if(n)sum+=(uint32_t)*p<<8;
    while(sum>>16)sum=(sum&65535u)+(sum>>16);
    return sum;
}
static inline int dns_ipv4_answer(const RadioDns *q,const RadioRoute *route,
        uint32_t epoch,const uint8_t *p,size_t n,uint32_t *ip)
{
    if(!q||!route||!p||n<28||p[0]!=0x45||p[9]!=17||
       (radio_be16(p+6)&0xbfffu)||radio_be32(p+16)!=route->local)return 0;
    unsigned total=radio_be16(p+2),udp=radio_be16(p+24);
    if(total>n||total!=20+udp||udp<20||udp>8+DNS_MAX||
       !radio_be16(p+26)||dns_checksum_sum(p,20,0)!=65535)return 0;
    uint32_t sum=dns_checksum_sum(p+12,8,17u+udp);
    if(dns_checksum_sum(p+20,udp,sum)!=65535)return 0;
    return dns_answer(q,route,epoch,radio_be32(p+12),radio_be16(p+20),
                      radio_be16(p+22),p+28,udp-8,ip);
}
#endif
