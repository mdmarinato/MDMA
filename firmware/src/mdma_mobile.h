/* SPDX-License-Identifier: GPL-3.0-only */
/* Read-only fm1-base screen protocol for FM1Mirror. Only the canonical
 * one-byte requests are accepted. No panel, storage or remote commands.
 * See docs/accessibility.md for the client revisions and wire format. */
#pragma once

enum { MOBILE_HELLO=0x50, MOBILE_RECT=0x51, MOBILE_FILL=0x52, MOBILE_BODY=127 };
_Static_assert(2+((MOBILE_BODY+7)*8+6)/7<=SCREEN_PACKET,"mobile packet too large");

/* SysEx packs low bits first. All callers supply at most MOBILE_BODY bytes. */
static bool mobile_send(unsigned cmd,const uint8_t *body,unsigned n)
{
    if(n>MOBILE_BODY)return false;
    uint8_t packet[SCREEN_PACKET]={0xf0};
    const uint8_t header[]={0,0x59,cmd,n,0,0};
    unsigned bits=0,acc=0,size=1,sum=0;
    for(unsigned i=0;i<n+7;i++){
        unsigned b;
        if(i<6)b=header[i];
        else if(i<n+6){b=body[i-6];sum+=b;}
        else b=(uint8_t)~sum;
        acc|=b<<bits;
        bits+=8;
        while(bits>=7){
            packet[size++]=acc&127;
            acc>>=7;
            bits-=7;
        }
    }
    if(bits)packet[size++]=acc;
    packet[size++]=0xf7;
    return access_send(packet,size);
}

static bool mobile_hello(bool on)
{
    const uint8_t hello[]={1,on,239,239};
    return mobile_send(MOBILE_HELLO,hello,sizeof hello);
}

static bool mobile_request(const uint8_t *p,unsigned n)
{
    /* pack7(00 59 50 01 00 00 op ~op), without the MIDI delimiters.
     * Matching all ten words checks the length, checksum and padding. */
    static const uint8_t requests[][10]={
        {0,50,65,10,0,0, 0,0,127,1},
        {0,50,65,10,0,0,64,0,126,1},
        {0,50,65,10,0,0, 0,1,125,1}
    };
    if(n!=10 || p[0])return false;
    for(unsigned op=0;op<3;op++){
        if(memcmp(p,requests[op],10))continue;
        /* The Android app probes both formats on the same cable. */
        if(mirror.active && !mirror.mobile && !mirror_expired())return true;
        if(op==0){
            mirror_stop();
            mobile_hello(false);
        }else mirror_start(op==2,true);
        return true;
    }
    return false;
}

/* Queue only the command and body. Assign the sequence on delivery so a
 * cancelled tile, a privacy change or a busy USB endpoint cannot skip a number. */
static bool mobile_encode(unsigned x,unsigned y,unsigned w,unsigned h,
                          const uint16_t *src,unsigned stride)
{
    uint8_t msg[1+MOBILE_BODY]={MOBILE_RECT,x,y,w,h,0};
    uint16_t cache[64]={0},last=0;
    unsigned size=6,total=w*h;
    for(unsigned i=0;i<total;){
        uint16_t raw=src[(i/w)*stride+i%w];
        uint16_t colour=(uint16_t)((raw>>8)|(raw<<8));
        unsigned end=i+1;
        while(end<total && src[(end/w)*stride+end%w]==raw)end++;
        if(!i && end==total){
            msg[0]=MOBILE_FILL;
            msg[size++]=colour>>8;
            msg[size++]=colour;
            break;
        }
        unsigned k=((unsigned)colour*40503u>>10)&63;
        while(i<end){
            unsigned count=end-i;
            if(size+3>sizeof msg){
                if(h<=1)return false;
                unsigned half=h/2;
                return mobile_encode(x,y,w,half,src,stride) &&
                       mobile_encode(x,y+half,w,h-half,src+half*stride,stride);
            }
            if(colour==last){
                if(count>128)count=128;
                msg[size++]=count-1;
            }else if(cache[k]==colour){
                msg[size++]=0x80u+k;
                count=1;
            }else{
                if(count>64)count=64;
                msg[size++]=0xc0u+count-1;
                msg[size++]=colour>>8;
                msg[size++]=colour;
                cache[k]=colour;
            }
            last=colour;
            i+=count;
        }
    }
    return mirror_enqueue(msg,size);
}

static void mobile_drain(void)
{
    if(mirror.info){
        if(mobile_hello(true))mirror.info=false;
    }else if(mirror.blank){
        const uint8_t black[]={0,0,240,240,mirror.seq,0,0};
        if(mobile_send(MOBILE_FILL,black,sizeof black)){
            mirror.blank=false;
            mirror.seq++;
        }
    }else if(mirror.read<mirror.write){
        uint8_t *p=screen_queue+mirror.read;
        p[6]=mirror.seq;
        if(mobile_send(p[1],p+2,p[0]-1)){
            mirror.read+=p[0]+1;
            mirror.seq++;
        }
    }else{
        mirror.read=mirror.write=0;
        if(mirror.redraw && !mirror.hidden)panel_show();
    }
}
