/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#define MINIMP3_NO_SIMD
#include "stream_decoder.h"
static RadioIngest r;
static RadioDecoder d;
static unsigned callbacks;
static int blocked(void *ctx,const int16_t *p,unsigned n,unsigned channels,unsigned hz)
{(void)ctx;(void)p;(void)n;(void)channels;(void)hz;++callbacks;return 0;}
int main(int argc,char **argv)
{
    assert(argc==2);
    FILE *f=fopen(argv[1],"rb");assert(f);uint8_t buf[2048];
    size_t n=fread(buf,1,sizeof buf,f);fclose(f);assert(n==sizeof buf);
    uint32_t old=ri_begin(&r);rd_begin(&d,old);
    const char hdr[]="HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\n\r\n";
    assert(ri_feed(&r,old,(const uint8_t *)hdr,sizeof hdr-1)==sizeof hdr-1);
    assert(ri_feed(&r,old,buf,n)==n);
    for(unsigned i=0;i<300&&!d.pending;i++)assert(rd_step(&d,&r,old,blocked,0)==RD_PROGRESS);
    assert(d.pending&&rd_step(&d,&r,old,blocked,0)==RD_BLOCKED&&callbacks==1);
    size_t count=r.used;assert(rd_step(&d,&r,old,blocked,0)==RD_BLOCKED&&r.used==count&&callbacks==2);
    ri_stop(&r);uint32_t next=ri_begin(&r);
    assert(rd_step(&d,&r,old,blocked,0)==RD_ERROR&&!d.pending&&callbacks==2);
    rd_begin(&d,next);
    assert(rd_step(&d,&r,next,blocked,0)==RD_WAIT&&!d.pending);
    assert(ri_feed(&r,old,buf,n)==0);
    puts("stream decoder: stop/retune invalidates pending PCM, no duplicate consumption");
    return 0;
}
