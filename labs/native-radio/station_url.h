/* SPDX-License-Identifier: GPL-3.0-only
 * Bounded explicit HTTPS endpoint for a future local station picker.
 * No credential/fragment/IP literal, alternate port, redirect or discovery.
 * Input is a counted ASCII span; no network or implicit activation. */
#ifndef MDMA_NATIVE_STATION_URL_H
#define MDMA_NATIVE_STATION_URL_H
#include "dns.h"
enum { NSS_PATH_MAX=256, NSU_MAX=520 };
typedef struct { char host[DNS_NAME],path[NSS_PATH_MAX]; } StationEndpoint;
enum { NSU_OK,NSU_SCHEME,NSU_HOST,NSU_PORT,NSU_TARGET,NSU_LENGTH };
static inline int nsu_hex(unsigned c)
{
    c=dns_lower(c);
    return c>='0'&&c<='9'?(int)(c-'0'):c>='a'&&c<='f'?(int)(c-'a'+10):-1;
}
static inline int nsu_target(const char *p,size_t n)
{
    for(size_t i=0;i<n;++i){
        unsigned c=(unsigned char)p[i];
        if(c=='%'){
            if(n-i<3)return 0;
            int a=nsu_hex((unsigned char)p[i+1]),b=nsu_hex((unsigned char)p[i+2]);
            if(a<0||b<0)return 0;
            unsigned v=(unsigned)(a*16+b);
            if(v<32||v==127||v=='\\')return 0;
            i+=2;
        }else if(!(dns_char(c)||c=='.'||c=='_'||c=='~'||c=='/'||c=='?'||
                    c==':'||c=='@'||c=='!'||c=='$'||c=='&'||c=='\''||
                    c=='('||c==')'||c=='*'||c=='+'||c==','||c==';'||c=='='))return 0;
    }
    return 1;
}
static inline int nsu_host(const char *p,size_t n)
{
    if(!n||n>=DNS_NAME)return 0;
    size_t label=0;unsigned dots=0,alpha=0;
    for(size_t i=0;i<n;++i){
        unsigned c=(unsigned char)p[i];
        if(c=='.'){
            if(!label||p[i-1]=='-')return 0;
            ++dots;label=0;
        }else{
            if(!dns_char(c)||label==63||(!label&&c=='-'))return 0;
            ++label;alpha|=(dns_lower(c)>='a'&&dns_lower(c)<='z');
        }
    }
    return dots&&alpha&&label&&p[n-1]!='-';
}
/* Failed parsing leaves output unchanged. Canonical host lowercase, path
 * and query preserved byte-for-byte (except insertion of default '/'). */
static inline unsigned nsu_parse(StationEndpoint *out,const char *url,size_t n)
{
    static const char prefix[]="https://";
    if(!out||!url||n>NSU_MAX)return NSU_LENGTH;
    if(n<sizeof prefix-1||memcmp(url,prefix,sizeof prefix-1))return NSU_SCHEME;
    size_t start=sizeof prefix-1,end=start;
    while(end<n&&url[end]!=':'&&url[end]!='/'&&url[end]!='?')++end;
    size_t hn=end-start;
    if(!nsu_host(url+start,hn))return NSU_HOST;
    size_t at=end;
    if(at<n&&url[at]==':'){
        if(n-at<4||memcmp(url+at,":443",4))return NSU_PORT;
        at+=4;
        if(at<n&&url[at]!='/'&&url[at]!='?')return NSU_PORT;
    }
    size_t pn=n-at,slash=at==n||url[at]=='?';
    if(pn+slash>=NSS_PATH_MAX)return NSU_LENGTH;
    if(!nsu_target(url+at,pn))return NSU_TARGET;
    for(size_t i=0;i<hn;++i)out->host[i]=(char)dns_lower((unsigned char)url[start+i]);
    out->host[hn]=0;
    if(slash)out->path[0]='/';
    memcpy(out->path+slash,url+at,pn);out->path[slash+pn]=0;
    return NSU_OK;
}
#endif
