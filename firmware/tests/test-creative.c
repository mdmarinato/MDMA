/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint32_t plat_ms(void){return 22;}
static uint32_t plat_lock(void){return 0;}
static void plat_unlock(uint32_t mask){assert(mask==0);}
static void plat_net_udp_close(uint16_t port){assert(port==49152);}
static int plat_net_udp_open(uint16_t port,void (*cb)(void *,uint32_t,uint16_t,const uint8_t *,uint32_t,int64_t),void *ctx)
{
    assert(port==49152 && cb && !ctx);
    return 0;
}
#include "mdma_network_listen.h"

static uint8_t block[8192];
static int32_t mix[514];
static void render(void)
{
    memset(mix,0,sizeof mix);
    mix[512]=111;mix[513]=222;
    mdma_network_mix(mix,256,4096);
    assert(mix[512]==111 && mix[513]==222);
    for(unsigned i=0;i<512;i++)assert(mix[i]>=-32768 && mix[i]<=32767);
}
static void constant(int16_t l,int16_t r)
{
    for(unsigned i=0;i<sizeof block;i+=4){
        block[i]=(uint8_t)l;block[i+1]=(uint16_t)l>>8;
        block[i+2]=(uint8_t)r;block[i+3]=(uint16_t)r>>8;
    }
}
int main(void)
{
    assert(!creative_ready() && creative_state()==CREATIVE_LIVE);
    assert(!creative_action(CREATIVE_CAPTURE));
    assert(!creative_action(CREATIVE_LOOP) && !creative_action(CREATIVE_GRAIN));
    assert(creative_get(0)==96 && creative_get(3)==127);
    constant(10000,20000);
    hub_audio(block,sizeof block);hub_audio(block,sizeof block);
    render();assert(mix[0]==10000 && mix[1]==20000);
    assert(creative_action(CREATIVE_CAPTURE));
    for(unsigned i=0;i<64;i++){
        if((i&7u)==0)hub_audio(block,sizeof block);
        assert(!creative_ready());
        render();assert(mix[0]==10000 && mix[1]==20000);
    }
    assert(creative_ready() && creative_state()==CREATIVE_LOOP);
    for(unsigned i=0;i<CLIP_LEN;i++)assert(clip_pcm[i]==15000);
    creative_set(CREATIVE_MIX,200);assert(creative_get(CREATIVE_MIX)==127);
    render();assert(mix[510]==15000 && mix[511]==15000);
    creative_set(CREATIVE_MIX,0);render();assert(mix[0]==10000 && mix[1]==20000);
    creative_set(CREATIVE_MIX,127);
    hub_audio(0,0);
    /* Live input stopped. The RAM loop must play across more than one seam. */
    for(unsigned i=0;i<130;i++){render();assert(mix[0]==15000 && mix[511]==15000);}
    assert(creative_action(CREATIVE_GRAIN));
    render();assert(mix[511]==15000);
    for(unsigned i=0;i<CLIP_LEN;i++)clip_pcm[i]=(i<CLIP_LEN/2)?-32768:32767;
    creative_set(CREATIVE_POSITION,127);
    for(unsigned i=0;i<40;i++)render();
    assert(mix[0]==32767);
    creative_set(CREATIVE_POSITION,0);
    for(unsigned i=0;i<40;i++)render();
    assert(mix[0]==-32768);
    for(unsigned i=0;i<512;i++){
        creative_set(CREATIVE_SIZE,i%128);
        creative_set(CREATIVE_POSITION,i%2?127:0);
        creative_set(CREATIVE_TONE,i%128);
        render();
    }
    assert(creative_action(CREATIVE_LIVE) && creative_ready());
    render();assert(!mix[0] && !mix[511]);
    assert(creative_action(CREATIVE_CLEAR) && !creative_ready());
    for(unsigned i=0;i<CLIP_LEN;i++)assert(!clip_pcm[i]);
    listen_set(1);
    constant(20000,-20000);
    for(unsigned i=0;i<16;i++)receive_audio(NULL,1,1,block,512,0);
    creative_set(CREATIVE_TONE,0);render();
    assert(mix[0]>0 && mix[0]<20000 && mix[1]<0 && mix[1]>-20000);
    assert(creative_action(CREATIVE_CAPTURE));render();
    listen_set(0);
    assert(creative_state()==CREATIVE_LIVE && !creative_ready());
    puts("Radio sampler, loop, granular windows, tone, UDP cancellation and clearing passed");
}
