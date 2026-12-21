/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>
enum { CAP_MIX, CAP_SYNTH, CAP_RADIO, CAP_SILENT, CAP_COUNT };
static volatile unsigned capture_source;
static const char *const capture_names[CAP_COUNT]={"MIX","SYNTH","RADIO","SILENT"};

#if defined(MDMA_TARGET) || defined(MDMA_CAPTURE_TEST)
void mdma_network_mix(int32_t *,uint32_t,uint32_t);
#include "mdma_bluetooth.h"

/* Latch the route once per block. The DAC always receives the live mix.
 * USB monitoring is added by the platform only after capture. */
static int32_t isolated[256*2];
static inline int32_t capture_gain(int32_t sample,int32_t master)
{
    int32_t v=(sample*master)>>12;
    return v>32767?32767:v< -32767?-32767:v;
}

static const int32_t *capture_render(int32_t *synth,unsigned frames,int32_t master)
{
    unsigned mode=capture_source;
    unsigned words=2*frames;
    if(mode==CAP_MIX || mode==CAP_SILENT){
        mdma_network_mix(synth,frames,2048);
        mdma_bt_mix(synth,frames);
        if(mode==CAP_MIX)return synth;
        for(unsigned i=0;i<words;i++)isolated[i]=0;
        return isolated;
    }
    for(unsigned i=0;i<words;i++)isolated[i]=0;
    mdma_network_mix(isolated,frames,2048);
    mdma_bt_mix(isolated,frames);
    for(unsigned i=0;i<words;i++){
        int32_t radio=isolated[i],dry=synth[i];
        isolated[i]=capture_gain(mode==CAP_SYNTH?dry:radio,master);
        synth[i]=dry+radio;
    }
    return isolated;
}
#endif
