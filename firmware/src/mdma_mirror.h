/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-1 Big Screen v2. Each rectangle resets its own colour cache. The LCD
 * canvas is reused by the next drawing command, so queue encoded bytes only.
 * All transport and display work is on the foreground thread. */
#pragma once
enum { SCREEN_PACKET=156, SCREEN_QUEUE=24576, SCREEN_TILES=15*15 };
static struct {
    uint32_t hello,write,read;
    uint32_t stamp[SCREEN_TILES];
    uint8_t valid[SCREEN_TILES];
    bool active,info,redraw,hidden,blank,changed,mobile;
    uint8_t seq;
} mirror;
static uint8_t screen_queue[SCREEN_QUEUE] __attribute__((section(".pool")));

static void mirror_reset(void)
{
    mirror.write=mirror.read=0;
    mirror.changed=false;
    memset(mirror.valid,0,sizeof mirror.valid);
}

static bool mirror_expired(void)
{
    return fm1_ms-mirror.hello>=(mirror.mobile?6000u:3000u);
}

static void mirror_stop(void)
{
    mirror_reset();
    mirror.active=mirror.info=mirror.blank=mirror.redraw=mirror.mobile=false;
}

static void mirror_start(bool all,bool mobile)
{
    if(!mirror.active || mirror.mobile!=mobile || all || mirror_expired()){
        mirror.mobile=mobile;
        mirror_reset();
        mirror.hidden=false;
        mirror.blank=false;
        mirror.redraw=true;
    }
    mirror.hello=fm1_ms;
    mirror.active=mirror.info=true;
}

static void mirror_private(bool hidden)
{
    if(!mirror.active || mirror.hidden==hidden)return;
    mirror_reset();
    mirror.hidden=mirror.blank=hidden;
    mirror.redraw=!hidden;
}

static bool mirror_enqueue(const uint8_t *message,unsigned size)
{
    if(mirror.write+size+1>sizeof screen_queue)return false;
    screen_queue[mirror.write++]=(uint8_t)size;
    memcpy(screen_queue+mirror.write,message,size);
    mirror.write+=size;
    return true;
}

#include "mdma_mobile.h"

static unsigned mirror_run(uint8_t *p,unsigned n)
{
    if(n<=32){p[0]=0x40u+(n-1);return 1;}
    n-=33;
    p[0]=0x60u+(n>>7);p[1]=n&127;
    return 2;
}

static void mirror_rect_header(uint8_t *p,unsigned x,unsigned y,unsigned w,unsigned h)
{
    p[0]=0xf0;p[1]=0x7d;p[2]='B';p[3]='S';p[4]=2;
    p[5]=x&127;p[6]=x>>7;p[7]=y&127;p[8]=y>>7;
    p[9]=w&127;p[10]=w>>7;p[11]=h&127;p[12]=h>>7;
}

/* Up to 16x16 pixels. Split a dense tile horizontally until each complete
 * message fits the USB queue, even when every pixel has a different colour. */
static bool mirror_encode(unsigned x,unsigned y,unsigned w,unsigned h,
                          const uint16_t *src,unsigned stride)
{
    if(mirror.mobile)return mobile_encode(x,y,w,h,src,stride);
    uint16_t cache[64]={0},last=0;
    uint8_t packet[SCREEN_PACKET];
    unsigned size=13,run=0;
    for(unsigned j=0;j<h;j++)for(unsigned i=0;i<w;i++){
        uint16_t v=src[j*stride+i],c=(uint16_t)((v>>8)|(v<<8));
        if(c==last){run++;continue;}
        if(size+8>SCREEN_PACKET){
            if(h<=1)return false;
            unsigned half=h/2;
            return mirror_encode(x,y,w,half,src,stride) &&
                   mirror_encode(x,y+half,w,h-half,src+stride*half,stride);
        }
        if(run){size+=mirror_run(packet+size,run);run=0;}
        unsigned k=((c>>11)*3+((c>>5)&63)*5+(c&31)*7)&63;
        if(cache[k]==c)packet[size++]=(uint8_t)k;
        else{
            packet[size++]=0x70u+(c>>14);
            packet[size++]=(c>>7)&127;
            packet[size++]=c&127;
            cache[k]=c;
        }
        last=c;
    }
    if(run)size+=mirror_run(packet+size,run);
    packet[size++]=0xf7;
    mirror_rect_header(packet,x,y,w,h);
    if(!mirror_enqueue(packet,size))return false;
    mirror.changed=true;
    return true;
}

static void mirror_region(unsigned x,unsigned y,unsigned w,unsigned h,const uint16_t *pixels)
{
    if(!mirror.active || mirror.hidden || !w || !h || x>=240 || y>=240 ||
       w>240-x || h>240-y)return;
    const bool full=x==0 && y==0 && w==240 && h==240;
    /* A full repaint may arrive in two bands. Retain the first band's
     * backpressure flag and use absolute tile coordinates in both. */
    const bool tiled=full || (x==0 && w==240 &&
        ((y==0 && h==160) || (y==160 && h==80)));
    if(tiled && !y)mirror.redraw=false;
    if(!tiled){
        for(unsigned j=y/16;j<=(y+h-1)/16;j++)
            for(unsigned i=x/16;i<=(x+w-1)/16;i++)mirror.valid[j*15+i]=0;
    }
    for(unsigned j=0;j<h;j+=16)for(unsigned i=0;i<w;i+=16){
        const uint16_t *src=pixels+j*w+i;
        unsigned at=((y+j)/16)*15+i/16;
        uint32_t stamp=0;
        if(tiled){
            for(unsigned row=0;row<16;row++)for(unsigned col=0;col<16;col++)
                stamp=(stamp^src[row*w+col])*16777619u;
            if(mirror.valid[at] && mirror.stamp[at]==stamp)continue;
        }
        unsigned before=mirror.write;
        if(!mirror_encode(x+i,y+j,w-i>16?16:w-i,h-j>16?16:h-j,src,w)){
            /* A slow host must not stall the LCD or music. Keep complete
             * rectangles and resample missing tiles once the queue drains. */
            mirror.write=before;
            mirror.redraw=true;
            return;
        }
        if(tiled){mirror.valid[at]=1;mirror.stamp[at]=stamp;}
    }
}

static void mirror_send(void)
{
    if(mirror.mobile){mobile_drain();return;}
    static const uint8_t info[]={0xf0,0x7d,'B','S',1,2,112,1,112,1,0,0xf7};
    static const uint8_t sync[]={0xf0,0x7d,'B','S',3,0xf7};
    if(mirror.info){
        if(access_send(info,sizeof info))mirror.info=false;
    }else if(mirror.blank){
        uint8_t packet[80];
        mirror_rect_header(packet,0,0,240,240);
        unsigned size=13;
        for(unsigned n=240*240;n;){
            unsigned count=n>2080?2080:n;
            size+=mirror_run(packet+size,count);
            n-=count;
        }
        packet[size++]=0xf7;
        if(access_send(packet,size)){mirror.blank=false;mirror.changed=true;}
    }else if(mirror.read<mirror.write){
        unsigned size=screen_queue[mirror.read];
        if(access_send(screen_queue+mirror.read+1,size))mirror.read+=size+1;
    }else{
        mirror.read=mirror.write=0;
        if(mirror.changed && access_send(sync,sizeof sync))mirror.changed=false;
        if(mirror.redraw && !mirror.hidden)panel_show();
    }
}
