/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#define MINIMP3_NO_SIMD
#include "stream_decoder.h"
static RadioIngest r;
static RadioDecoder d;
static const char hdr[]="HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\n\r\n";
static unsigned callbacks;
static int blocked(void *ctx,const int16_t *p,unsigned n,unsigned channels,unsigned hz)
{(void)ctx;(void)p;(void)n;(void)channels;(void)hz;++callbacks;return 0;}
static int16_t reference[MINIMP3_MAX_SAMPLES_PER_FRAME];
static unsigned reference_frames,reference_channels;
static size_t pending_bytes(void)
{
    assert(d.channels==1 || d.channels==2);
    assert(d.pending<=MINIMP3_MAX_SAMPLES_PER_FRAME/d.channels);
    return (size_t)d.pending*d.channels*sizeof *reference;
}
/* The actual foreground service grants two decoder steps per poll. Keep
 * the byte limit exact, including when the first header straddles queues. */
static void test_sync(const uint8_t *mp3,size_t size,unsigned prefix,unsigned split,uint8_t junk)
{
    static uint8_t body[RD_SKIP_LIMIT+1+2048];
    uint32_t epoch=ri_begin(&r);rd_begin(&d,epoch);
    assert(ri_feed(&r,epoch,(const uint8_t *)hdr,sizeof hdr-1)==sizeof hdr-1);
    assert(prefix+size<=sizeof body);
    memset(body,junk,prefix);
    memcpy(body+prefix,mp3,size);
    /* Put the first actual sync across the ring wrap. */
    r.head=(RI_CAP-(prefix+2)%RI_CAP)%RI_CAP;
    size_t sent=0,total=prefix+size;
    size_t end=split?prefix+split:total;
    unsigned steps=0;
    for(;;){
        sent+=ri_feed(&r,epoch,body+sent,end-sent);
        size_t before=r.used;
        int result=rd_step(&d,&r,epoch,blocked,0);
        assert(!callbacks);
        if(result==RD_ERROR){
            assert(prefix>RD_SKIP_LIMIT&&d.failed&&!d.pending);
            assert(sent-r.used==RD_SKIP_LIMIT);
            return;
        }
        if(result==RD_WAIT){
            assert(end<total&&sent==end&&r.used==3&&d.skipped==end-3);
            end=total;continue;
        }
        assert(result==RD_PROGRESS);
        if(d.pending){
            assert(prefix<=RD_SKIP_LIMIT&&d.frames==1&&!d.skipped);
            assert(d.pending==reference_frames&&d.channels==reference_channels);
            assert(!memcmp(d.pcm,reference,pending_bytes()));
            printf("sync: prefix=%u fill=%02x split=%u steps=%u, first PCM exact\n",prefix,junk,split,steps);
            assert(steps<=(prefix+255)/256+(split!=0));
            return;
        }
        assert(before>r.used&&before-r.used<=256&&d.skipped==sent-r.used);
        ++steps;
    }
}
int main(int argc,char **argv)
{
    assert(argc==2);
    FILE *f=fopen(argv[1],"rb");assert(f);uint8_t buf[2048];
    size_t n=fread(buf,1,sizeof buf,f);fclose(f);assert(n==sizeof buf);
    uint32_t old=ri_begin(&r);rd_begin(&d,old);
    assert(ri_feed(&r,old,(const uint8_t *)hdr,sizeof hdr-1)==sizeof hdr-1);
    assert(ri_feed(&r,old,buf,n)==n);
    for(unsigned i=0;i<300&&!d.pending;i++)assert(rd_step(&d,&r,old,blocked,0)==RD_PROGRESS);
    assert(d.pending&&rd_step(&d,&r,old,blocked,0)==RD_BLOCKED&&callbacks==1);
    reference_frames=d.pending;reference_channels=d.channels;
    memcpy(reference,d.pcm,pending_bytes());
    size_t count=r.used;assert(rd_step(&d,&r,old,blocked,0)==RD_BLOCKED&&r.used==count&&callbacks==2);
    ri_stop(&r);uint32_t next=ri_begin(&r);
    assert(rd_step(&d,&r,old,blocked,0)==RD_ERROR&&!d.pending&&callbacks==2);
    rd_begin(&d,next);
    assert(rd_step(&d,&r,next,blocked,0)==RD_WAIT&&!d.pending);
    assert(ri_feed(&r,old,buf,n)==0);
    callbacks=0;
    test_sync(buf,n,RD_SKIP_LIMIT,0,0x78);
    test_sync(buf,n,RD_SKIP_LIMIT,0,0xff);
    test_sync(buf,n,RD_SKIP_LIMIT+1,0,0x78);
    for(unsigned i=1;i<=3;i++)test_sync(buf,n,259,i,0x78);
    /* Stop scanning at a plausible header even before its full frame
     * arrives. Wait for the second header, then reject the false sync. */
    uint32_t epoch=ri_begin(&r);rd_begin(&d,epoch);
    assert(ri_feed(&r,epoch,(const uint8_t *)hdr,sizeof hdr-1)==sizeof hdr-1);
    uint8_t noise[160]={0};
    memcpy(noise+9,"\xff\xfb\x10\xc0",4); /* 104-byte frame */
    assert(ri_feed(&r,epoch,noise,32)==32);
    assert(rd_step(&d,&r,epoch,blocked,0)==RD_PROGRESS&&d.skipped==9);
    assert(rd_step(&d,&r,epoch,blocked,0)==RD_WAIT);
    assert(ri_feed(&r,epoch,noise+32,sizeof noise-32)==sizeof noise-32);
    assert(ri_feed(&r,epoch,buf,n)==n);
    assert(rd_step(&d,&r,epoch,blocked,0)==RD_PROGRESS&&d.skipped==sizeof noise);
    assert(rd_step(&d,&r,epoch,blocked,0)==RD_PROGRESS&&d.pending==reference_frames);
    assert(!memcmp(d.pcm,reference,pending_bytes())&&!callbacks);
    puts("stream decoder: stop/retune invalidates pending PCM, no duplicate consumption");
    return 0;
}
