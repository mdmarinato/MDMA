// SPDX-License-Identifier: GPL-3.0-only
// Exercise the production mono bar codec from a receiver callback. Only the
// readiness gate and platform services are simulated, not a second FIFO.
#pragma once
#ifdef MDMA_USB_INPUT_LABS
static uint32_t plat_lock(void){return 0;}
static void plat_unlock(uint32_t mask){assert(!mask);}
#endif
static unsigned listening,primed;
#define MDMA_CREATIVE_IMPLEMENTATION
#include "../src/mdma_creative.h"
#undef MDMA_CREATIVE_IMPLEMENTATION

static void bank_frame(unsigned valid,int16_t left,int16_t right)
{
    if(!capture_pending)return;
    if(!valid){
        assert(creative_action(CREATIVE_CANCEL));
        return;
    }
    int l=left,r=right;
    clip_process(CREATIVE_CAPTURE,&l,&r,128,128);
}

static void test_receiver_bank(void (*feed)(int))
{
    listening=primed=1;
    unsigned rev=creative_wave_revision();
    assert(creative_capture_bar(240,0));
    for(unsigned i=0;i<173;i++)feed(1);
    assert(creative_ready() && bar.frames==44100 && creative_wave_revision()==rev+1);
    Take *a=active_take;
    for(unsigned i=0;i<bar.count;i++)assert(clip_bar_pcm[i]==bar_encode(10000));
    assert(creative_capture_bar(240,0));
    for(unsigned i=0;i<86;i++)feed(-1);
    assert(capture_progress==86*256);
    feed(0);
    assert(!capture_pending && active_take==a && creative_wave_revision()==rev+1);
    listening=primed=0;
    for(unsigned i=0;i<2*44100;i++){
        int l=0,r=0;
        clip_process(creative_state(),&l,&r,128,128);
        unsigned pos=i%44100,edge=pos<22050?pos:44099-pos;
        int value=bar_decode(bar_encode(10000));
        if(edge<64)value=value*(int)edge/64;
        assert(l==r && l==value);
    }
}
