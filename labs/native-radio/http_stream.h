/* SPDX-License-Identifier: GPL-3.0-only
 * Incremental, allocation-free radio HTTP response framing. Host lab.
 * Caller handles URL parsing, DNS, verified TLS and timeout. */
#ifndef MDMA_HTTP_STREAM_H
#define MDMA_HTTP_STREAM_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
enum { RH_STATUS, RH_HEADERS, RH_BODY, RH_CHUNK, RH_DATA, RH_DATA_CR,
       RH_DATA_LF, RH_TRAILER, RH_DONE, RH_REDIRECT, RH_ERROR };
enum { RH_LINE_MAX=512, RH_HEADERS_MAX=4096, RH_CHUNK_MAX=1024*1024,RH_ICY_MAX=1024*1024 };
typedef struct {
    uint32_t remaining, content_length, header_bytes,icy_interval,icy_audio_left,icy_meta_left;
    unsigned line_len, state, status, got_cr, got_type, got_length, chunked, got_location,got_icy;
    char line[RH_LINE_MAX];
#ifndef MDMA_NATIVE_NO_REDIRECT_LOCATION
    char location[RH_LINE_MAX];
#endif
} RadioHttp;
typedef int (*RadioHttpSink)(void *,const uint8_t *,size_t);
static inline void rh_init(RadioHttp *h){memset(h,0,sizeof *h);}
static inline unsigned rh_lower(unsigned c){return c>='A'&&c<='Z'?c+32:c;}
static inline int rh_equal(const char *a,const char *b)
{
    while(*a&&*b&&rh_lower((unsigned char)*a)==rh_lower((unsigned char)*b)){++a;++b;}
    return !*a&&!*b;
}
static inline char *rh_find(char *s,char c)
{while(*s&&*s!=c)++s;return *s==c?s:0;}
static inline int rh_decimal(const char *s,uint32_t *n)
{
    uint32_t v=0;if(!*s)return 0;
    for(;*s;++s){unsigned c=(unsigned char)*s;if(c<'0'||c>'9'||v>(UINT32_MAX-(c-'0'))/10)return 0;v=v*10+c-'0';}
    *n=v;return 1;
}
static inline int rh_hex(const char *s,uint32_t *n)
{
    uint32_t v=0;unsigned digits=0;
    for(;*s&&*s!=';';++s){unsigned c=rh_lower((unsigned char)*s),d;
        if(c>='0'&&c<='9')d=c-'0';else if(c>='a'&&c<='f')d=c-'a'+10;else return 0;
        if(v>(RH_CHUNK_MAX-d)/16)return 0;
        v=v*16+d;++digits;
    }
    /* Extension syntax isn't interpreted; text already bounded and CRLF checked. */
    if(!digits)return 0;
    *n=v;return 1;
}
static inline void rh_bad(RadioHttp *h){h->state=RH_ERROR;}
/* Clean entity boundary cannot stop inside an ICY length or metadata
 * block. A final partial AUDIO interval is valid. */
static inline void rh_body_end(RadioHttp *h)
{
    h->state=h->icy_interval&&(!h->icy_audio_left||h->icy_meta_left)?RH_ERROR:RH_DONE;
}
static inline int rh_redirect_code(unsigned c){return c==301||c==302||c==303||c==307||c==308;}
static inline void rh_line(RadioHttp *h)
{
    char *s=h->line;
    if(h->state==RH_STATUS){
        const char *code=0;
        if(!strncmp(s,"HTTP/1.0 ",9)||!strncmp(s,"HTTP/1.1 ",9))code=s+9;
        else if(!strncmp(s,"ICY ",4))code=s+4;
        if(!code||strlen(code)<3||code[0]<'1'||code[0]>'5'||
           code[1]<'0'||code[1]>'9'||code[2]<'0'||code[2]>'9'||
           (code[3]&&code[3]!=' ')){rh_bad(h);return;}
        h->status=(unsigned)(code[0]-'0')*100u+(unsigned)(code[1]-'0')*10u+(unsigned)(code[2]-'0');
        if(h->status!=200&&!rh_redirect_code(h->status)){rh_bad(h);return;}
        h->state=RH_HEADERS;return;
    }
    if(h->state==RH_CHUNK){
        if(!rh_hex(s,&h->remaining)){rh_bad(h);return;}
        h->state=h->remaining?RH_DATA:RH_TRAILER;return;
    }
    if(h->state==RH_TRAILER){
        if(!*s)rh_body_end(h);
        else if(!rh_find(s,':')||*s==' '||*s=='\t')rh_bad(h);
        return;
    }
    if(!*s){
        if(rh_redirect_code(h->status)){h->state=h->got_location?RH_REDIRECT:RH_ERROR;return;}
        if(!h->got_type||(h->chunked&&h->got_length)){rh_bad(h);return;}
        h->remaining=h->content_length;h->icy_audio_left=h->icy_interval;
        if(h->chunked)h->state=RH_CHUNK;
        else if(h->got_length&&!h->remaining)rh_body_end(h);
        else h->state=RH_BODY;
        return;
    }
    char *v=rh_find(s,':');
    if(!v||v==s){rh_bad(h);return;}
    for(char *x=s;x<v;++x)if(!((*x>='A'&&*x<='Z')||(*x>='a'&&*x<='z')||(*x>='0'&&*x<='9')||*x=='-')){rh_bad(h);return;}
    *v++=0;while(*v==' '||*v=='\t')++v;
    char *end=v+strlen(v);while(end>v&&(end[-1]==' '||end[-1]=='\t'))*--end=0;
    if(rh_equal(s,"location")){
        if(h->got_location||!*v){rh_bad(h);return;}
#ifndef MDMA_NATIVE_NO_REDIRECT_LOCATION
        memcpy(h->location,v,strlen(v)+1);
#else
        /* No redirect-follow feature in the native transport; retain
         * presence only and discard the potentially credentialed URL. */
        memset(v,0,strlen(v));
#endif
        h->got_location=1;
    }else if(rh_equal(s,"content-type")){
        if(h->got_type){rh_bad(h);return;}
        char *semi=rh_find(v,';');if(semi)*semi=0;
        end=v+strlen(v);while(end>v&&end[-1]==' ')*--end=0;
        if(!rh_equal(v,"audio/mpeg")&&!rh_equal(v,"audio/mp3")&&h->status==200){rh_bad(h);return;}
        h->got_type=1;
    }else if(rh_equal(s,"transfer-encoding")){
        if(h->chunked||!rh_equal(v,"chunked")){rh_bad(h);return;}
        h->chunked=1;
    }else if(rh_equal(s,"content-length")){
        if(h->got_length||!rh_decimal(v,&h->content_length)){rh_bad(h);return;}
        h->got_length=1;
    }else if(rh_equal(s,"content-encoding")){
        if(!rh_equal(v,"identity"))rh_bad(h);
    }else if(rh_equal(s,"icy-metaint")){
        if(h->got_icy||!rh_decimal(v,&h->icy_interval)||h->icy_interval>RH_ICY_MAX)rh_bad(h);
        else h->got_icy=1;
    }
}
/* Returns bytes consumed. Sink's zero return leaves next payload byte unconsumed
 * and state intact; caller retries when space becomes available. */
static inline size_t rh_feed(RadioHttp *h,const uint8_t *p,size_t n,RadioHttpSink sink,void *arg)
{
    size_t i=0;
    while(i<n&&h->state<RH_DONE){
        if(h->state==RH_BODY||h->state==RH_DATA){
            size_t take=n-i;
            if((h->state==RH_DATA||h->got_length)&&take>h->remaining)take=h->remaining;
            if(!take){rh_bad(h);break;}
            if(h->icy_interval){
                if(h->icy_meta_left){
                    if(take>h->icy_meta_left)take=h->icy_meta_left;
                    h->icy_meta_left-=(uint32_t)take;
                    if(!h->icy_meta_left)h->icy_audio_left=h->icy_interval;
                }else if(!h->icy_audio_left){
                    take=1;h->icy_meta_left=(uint32_t)p[i]*16u;
                    if(!h->icy_meta_left)h->icy_audio_left=h->icy_interval;
                }else{
                    if(take>h->icy_audio_left)take=h->icy_audio_left;
                    if(!sink||!sink(arg,p+i,take))break;
                    h->icy_audio_left-=(uint32_t)take;
                }
            }else if(!sink||!sink(arg,p+i,take))break;
            i+=take;
            if(h->state==RH_DATA||h->got_length){
                h->remaining-=(uint32_t)take;
                if(!h->remaining){
                    if(h->state==RH_DATA)h->state=RH_DATA_CR;
                    else rh_body_end(h);
                }
            }
            continue;
        }
        unsigned c=p[i++];
        if(h->state==RH_DATA_CR||h->state==RH_DATA_LF){
            if(c!=(h->state==RH_DATA_CR?'\r':'\n')){rh_bad(h);break;}
            h->state=h->state==RH_DATA_CR?RH_DATA_LF:RH_CHUNK;continue;
        }
        if(h->state!=RH_CHUNK&&++h->header_bytes>RH_HEADERS_MAX){rh_bad(h);break;}
        if(h->got_cr){
            if(c!='\n'){rh_bad(h);break;}
            h->line[h->line_len]=0;rh_line(h);h->line_len=h->got_cr=0;
        }else if(c=='\r')h->got_cr=1;
        else if((c<32&&c!='\t')||c>126||h->line_len+1>=RH_LINE_MAX){rh_bad(h);break;}
        else h->line[h->line_len++]=(char)c;
    }
    return i;
}
static inline int rh_eof(RadioHttp *h)
{
    if(h->state==RH_BODY&&!h->got_length)rh_body_end(h);
    else if(h->state!=RH_DONE&&h->state!=RH_REDIRECT)rh_bad(h);
    return h->state==RH_DONE;
}
#endif
