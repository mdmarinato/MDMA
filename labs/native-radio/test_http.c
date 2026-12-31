/* SPDX-License-Identifier: GPL-3.0-only */
#include "http_stream.h"
#include <assert.h>
#include <stdio.h>
typedef struct { uint8_t out[128];size_t size;int blocked; } Buffer;
static int sink(void *arg,const uint8_t *p,size_t n)
{
    Buffer *b=arg;if(b->blocked||n>sizeof b->out-b->size)return 0;
    memcpy(b->out+b->size,p,n);b->size+=n;return 1;
}
static void drive(const char *s,unsigned step,RadioHttp *h,Buffer *b)
{
    size_t n=strlen(s),at=0;
    while(at<n&&h->state<RH_DONE){size_t k=n-at<step?n-at:step;size_t used=rh_feed(h,(const uint8_t *)s+at,k,sink,b);assert(used);at+=used;}
}
static void good(const char *s,int eof)
{
    for(unsigned step=1;step<40;++step){
        RadioHttp h;Buffer b={0};rh_init(&h);drive(s,step,&h,&b);
        if(eof)assert(rh_eof(&h));
        assert(h.state==RH_DONE&&b.size==5&&!memcmp(b.out,"abcde",5));
    }
}
static void bad(const char *s)
{
    RadioHttp h;Buffer b={0};rh_init(&h);drive(s,1,&h,&b);
    if(h.state!=RH_ERROR)rh_eof(&h);
    assert(h.state==RH_ERROR);
}
int main(void)
{
    good("HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\nContent-Length: 5\r\n\r\nabcde",0);
    good("ICY 200 OK\r\nContent-Type: audio/mp3\r\n\r\nabcde",1);
    good("HTTP/1.1 200 OK\r\ncontent-type: audio/mpeg; charset=x\r\nTransfer-Encoding: chunked\r\n\r\n3;X=Q\r\nabc\r\n2\r\nde\r\n0\r\nTrailer: x\r\n\r\n",0);
    bad("HTTP/1.1 200 OK\r\nContent-Type: audio/aac\r\n\r\na");
    bad("HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\nContent-Length: 9\r\n\r\nabc");
    bad("HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\nContent-Length: 9\r\nTransfer-Encoding: chunked\r\n\r\n");
    bad("HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\nIcy-MetaInt: 100\r\n\r\nabc");
    bad("HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\nTransfer-Encoding: chunked\r\n\r\n100001\r\n");
    bad("HTTP/1.1 200 OK\nContent-Type: audio/mpeg\r\n\r\nabc");
    bad("HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\nTransfer-Encoding: chunked\r\n\r\n3\r\nabcX");
    RadioHttp h;Buffer b={0};rh_init(&h);
    drive("HTTP/1.1 302 Found\r\nLocation: https://example.invalid/stream\r\n\r\n",2,&h,&b);
    assert(h.state==RH_REDIRECT&&!strcmp(h.location,"https://example.invalid/stream")&&!b.size);
    rh_init(&h);drive("HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\nContent-Length: 5\r\n\r\n",1,&h,&b);
    b.blocked=1;assert(rh_feed(&h,(const uint8_t *)"abcde",5,sink,&b)==0&&h.remaining==5);
    b.blocked=0;assert(rh_feed(&h,(const uint8_t *)"abcde",5,sink,&b)==5&&h.state==RH_DONE&&b.size==5);
    /* Retune clears partial headers and prior redirect state. */
    rh_init(&h);assert(h.state==RH_STATUS&&!h.line_len&&!h.got_location);
    char excessive[560];memset(excessive,'a',sizeof excessive);excessive[sizeof excessive-1]=0;
    bad(excessive);
    puts("HTTP framing: split fragments, MP3, chunking, limits, redirect, backpressure and reset OK");
    return 0;
}
