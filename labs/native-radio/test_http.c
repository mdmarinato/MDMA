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
static const uint8_t icy_body[]={ 'a','b',1,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,'c','d',0,'e' };
static void icy_tests(void)
{
    const char *head="ICY 200 OK\r\nContent-Type: audio/mpeg\r\nIcy-MetaInt: 2\r\nContent-Length: 23\r\n\r\n";
    const char *chunk_head="HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\nIcy-MetaInt: 2\r\nTransfer-Encoding: chunked\r\n\r\n";
    for(unsigned mode=0;mode<2;mode++)for(unsigned step=1;step<30;step++){
        uint8_t wire[256];size_t n=0;
        const char *header=mode?chunk_head:head;
        memcpy(wire,header,strlen(header));n=strlen(header);
        if(!mode){memcpy(wire+n,icy_body,sizeof icy_body);n+=sizeof icy_body;}
        else{
            for(unsigned j=0;j<sizeof icy_body;j++){
                memcpy(wire+n,"1\r\n",3);n+=3;wire[n++]=icy_body[j];memcpy(wire+n,"\r\n",2);n+=2;
            }
            memcpy(wire+n,"0\r\n\r\n",5);n+=5;
        }
        RadioHttp h;Buffer b={0};rh_init(&h);size_t pos=0;
        while(pos<n){
            size_t k=n-pos<step?n-pos:step;size_t got=rh_feed(&h,wire+pos,k,sink,&b);
            assert(got);pos+=got;
        }
        assert(h.state==RH_DONE&&b.size==5&&!memcmp(b.out,"abcde",5));
    }
    RadioHttp h;Buffer b={0};rh_init(&h);drive(head,3,&h,&b);
    b.blocked=1;assert(!rh_feed(&h,icy_body,sizeof icy_body,sink,&b)&&h.icy_audio_left==2&&h.remaining==23);
    b.blocked=0;assert(rh_feed(&h,icy_body,7,sink,&b)==7&&b.size==2&&h.icy_meta_left==12);
    assert(rh_eof(&h)==0&&h.state==RH_ERROR);
    bad("ICY 200 OK\r\nContent-Type: audio/mpeg\r\nIcy-MetaInt: 2\r\nContent-Length: 2\r\n\r\nab");
    bad("ICY 200 OK\r\nContent-Type: audio/mpeg\r\nIcy-MetaInt: 2\r\nIcy-MetaInt: 3\r\n\r\nabc");
    puts("ICY metadata binary discarded across every chunk and split, backpressure/truncation guards passed");
}
int main(void)
{
    good("HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\nContent-Length: 5\r\n\r\nabcde",0);
    good("ICY 200 OK\r\nContent-Type: audio/mp3\r\n\r\nabcde",1);
    good("HTTP/1.1 200 OK\r\ncontent-type: audio/mpeg; charset=x\r\nTransfer-Encoding: chunked\r\n\r\n3;X=Q\r\nabc\r\n2\r\nde\r\n0\r\nTrailer: x\r\n\r\n",0);
    bad("HTTP/1.1 200 OK\r\nContent-Type: audio/aac\r\n\r\na");
    bad("HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\nContent-Length: 9\r\n\r\nabc");
    bad("HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\nContent-Length: 9\r\nTransfer-Encoding: chunked\r\n\r\n");
    bad("HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\nIcy-MetaInt: 1048577\r\n\r\nabc");
    bad("HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\nTransfer-Encoding: chunked\r\n\r\n100001\r\n");
    bad("HTTP/1.1 200 OK\nContent-Type: audio/mpeg\r\n\r\nabc");
    bad("HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\nTransfer-Encoding: chunked\r\n\r\n3\r\nabcX");
    RadioHttp h;Buffer b={0};rh_init(&h);
    drive("HTTP/1.1 302 Found\r\nLocation: https://example.invalid/stream\r\n\r\n",2,&h,&b);
    assert(h.state==RH_REDIRECT&&!b.size&&h.got_location);
#ifndef MDMA_NATIVE_NO_REDIRECT_LOCATION
    assert(!strcmp(h.location,"https://example.invalid/stream"));
#else
    for(size_t i=0;i+sizeof "example.invalid"-1<=sizeof h.line;i++)assert(memcmp(h.line+i,"example.invalid",sizeof "example.invalid"-1));
#endif
    rh_init(&h);drive("HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\nContent-Length: 5\r\n\r\n",1,&h,&b);
    b.blocked=1;assert(rh_feed(&h,(const uint8_t *)"abcde",5,sink,&b)==0&&h.remaining==5);
    b.blocked=0;assert(rh_feed(&h,(const uint8_t *)"abcde",5,sink,&b)==5&&h.state==RH_DONE&&b.size==5);
    /* Retune clears partial headers and prior redirect state. */
    rh_init(&h);assert(h.state==RH_STATUS&&!h.line_len&&!h.got_location);
    char excessive[560];memset(excessive,'a',sizeof excessive);excessive[sizeof excessive-1]=0;
    bad(excessive);
    icy_tests();
    puts("HTTP framing: split fragments, MP3, chunking, limits, redirect, backpressure and reset OK");
    return 0;
}
