/* SPDX-License-Identifier: GPL-3.0-only */
/* Optional arguments are raw SysEx recordings for the two client decoders. */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#define MDMA_ACCESS_TEST 1
#define APP_VER "test"
static bool access_send(const uint8_t *,unsigned);
#define main panel_suite
#include "test-panel.c"
#undef main

static FILE *recording;
static bool blocked;
static unsigned sequence,rects,fills,hellos,off;
static uint16_t pixels[240*240];
static const uint8_t refresh[]={0,50,65,10,0,0,0,1,125,1};
static const uint8_t pulse[]={0,50,65,10,0,0,64,0,126,1};
static const uint8_t stop[]={0,50,65,10,0,0,0,0,127,1};
static const uint8_t android[]={125,'B','S',0,2,1};

static bool access_send(const uint8_t *p,unsigned n)
{
    if(blocked)return false;
    assert(n<=156 && n>=6 && p[0]==240 && p[n-1]==247);
    if(recording)assert(fwrite(p,1,n,recording)==n);
    if(p[1]==125){assert(p[2]=='B' && p[3]=='S');return true;}
    uint8_t msg[156]={0};
    for(unsigned i=0;i<n-2;i++){
        assert(p[i+1]<128);
        for(unsigned bit=0;bit<7;bit++){
            unsigned pos=i*7+bit;
            msg[pos/8]|=((p[i+1]>>bit)&1)<<(pos%8);
        }
    }
    unsigned size=msg[3],sum=0;
    assert(!msg[0] && msg[1]==89 && !msg[4] && !msg[5]);
    assert(size+7==(n-2)*7/8);
    const uint8_t *b=msg+6;
    for(unsigned i=0;i<=size;i++)sum+=b[i];
    assert((sum&255)==255);
    if(msg[2]==0x50){
        assert(size==4 && b[0]==1 && b[2]==239 && b[3]==239);
        if(b[1])hellos++;else off++;
        return true;
    }
    unsigned x=b[0],y=b[1],w=b[2],h=b[3],i=5,at=0;
    assert(w && h && x+w<=240 && y+h<=240 && b[4]==(uint8_t)sequence++);
    uint16_t cache[64]={0},colour=0;
    if(msg[2]==0x52){
        fills++;assert(size==7);
        for(unsigned j=0;j<h;j++)for(unsigned k=0;k<w;k++)
            pixels[(y+j)*240+x+k]=(b[5]<<8)|b[6];
    }else{
        rects++;assert(msg[2]==0x51);
        while(i<size){
            unsigned op=b[i++],count=1;
            if(op<128)count=op+1;
            else if(op<192)colour=cache[op&63];
            else{
                assert(i+2<=size);
                colour=(b[i]<<8)|b[i+1];i+=2;
                cache[(colour*40503u>>10)&63]=colour;
                count=(op&63)+1;
            }
            assert(at+count<=w*h);
            while(count--){pixels[(y+at/w)*240+x+at%w]=colour;at++;}
        }
        assert(at==w*h);
    }
    return true;
}

static void drain_mobile(void)
{
    for(unsigned i=0;i<4000;i++){
        access_poll(true);
        if(!mirror.info && !mirror.blank && !mirror.write && !mirror.changed)return;
    }
    assert(!"screen queue did not drain");
}

static void dense_frame(void)
{
    for(unsigned i=0;i<240*240;i++)cv_px[i]=(uint16_t)(i*46337u);
    for(unsigned i=0;i<20;i++){
        mirror_region(0,0,240,240,cv_px);
        if(!i)assert(mirror.redraw);
        drain_mobile();
        if(!mirror.redraw)return;
    }
    assert(!"dense frame failed to converge");
}

int main(int argc,char **argv)
{
    panel_defaults();
    page=PAGE_HOME;
    for(unsigned i=0;i<sizeof refresh;i++){
        uint8_t bad[sizeof refresh];
        memcpy(bad,refresh,sizeof bad);bad[i]^=2;
        assert(!access_request(bad,sizeof bad) && !mirror.active);
        assert(!access_request(refresh,i));
    }
    if(argc>1){recording=fopen(argv[1],"wb");assert(recording);}
    assert(access_request(refresh,sizeof refresh));drain_mobile();
    assert(hellos==1 && mirror.mobile);
    uint16_t flat[]={0x00f8,0x00f8,0x00f8};
    mirror_region(237,239,3,1,flat);
    blocked=true;access_poll(true);assert(!mirror.read && !sequence);
    blocked=false;drain_mobile();
    assert(fills==1 && pixels[240*240-1]==0xf800);
    uint16_t pattern[]={0,0,0x1234,0x1234,0x5678,0x1234};
    mirror_region(1,2,3,2,pattern);drain_mobile();
    assert(rects==1 && pixels[2*240+3]==0x3412 && pixels[3*240+2]==0x7856);
    for(unsigned row=0;row<3;row++){
        mirror_region(3,4,3,2,pattern);
        advanced_detail=true;page=PAGE_ADVANCED;
        advanced_row=row==0?ADV_BT:row==1?ADV_WIFI:ADV_RADIO;
        access_poll(true);
        assert(mirror.hidden && !mirror.write);
        mirror_region(0,0,3,2,pattern);drain_mobile();
        for(unsigned i=0;i<240*240;i++)assert(!pixels[i]);
        if(row==1){assert(access_request(refresh,sizeof refresh));drain_mobile();assert(mirror.hidden);}
        page=PAGE_HOME;access_poll(true);assert(mirror.redraw && !mirror.hidden);
    }
    dense_frame();
    for(unsigned i=0;i<240*240;i++)assert(pixels[i]==(uint16_t)(cv_px[i]<<8|cv_px[i]>>8));
    unsigned before=sequence;
    assert(access_request(pulse,sizeof pulse));drain_mobile();
    mirror_region(0,0,240,240,cv_px);drain_mobile();assert(sequence==before);
    if(recording){fclose(recording);recording=NULL;}
    assert(access_request(stop,sizeof stop) && !mirror.active && off==1);
    fm1_ms=UINT32_MAX-3000;
    access_request(refresh,sizeof refresh);
    fm1_ms+=5999;access_poll(true);assert(mirror.active);
    fm1_ms++;access_poll(true);assert(!mirror.active);
    access_request(refresh,sizeof refresh);
    mirror_region(1,2,3,2,pattern);
    if(argc>2){recording=fopen(argv[2],"wb");assert(recording);}
    assert(access_request(android,sizeof android));
    assert(!mirror.mobile && !mirror.write);
    assert(access_request(refresh,sizeof refresh) && !mirror.mobile);
    drain_mobile();dense_frame();
    if(recording)fclose(recording);
    access_poll(false);assert(!mirror.active && !mirror.write);
    puts("Mobile mirror framing, pixels, privacy, timeout and dual Android probes passed");
    return 0;
}
