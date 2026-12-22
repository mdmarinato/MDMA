/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>
enum { CAP_MIX, CAP_SYNTH, CAP_RADIO, CAP_SILENT, CAP_COUNT };
static volatile unsigned capture_source;
static const char *const capture_names[CAP_COUNT]={"MIX","SYNTH","RADIO","SILENT"};

#if defined(MDMA_TARGET) || defined(MDMA_CAPTURE_TEST)
void mdma_network_mix(int32_t *,uint32_t,uint32_t);
#include "mdma_bluetooth.h"
#include "mdma_deck.h"

/* Latch the route once per block. The DAC always receives the live mix.
 * USB monitoring is added by the platform only after capture. */
static int32_t isolated[256*2];
static inline int32_t capture_gain(int32_t sample,int32_t master)
{
    int32_t v=(sample*master)>>12;
    return v>32767?32767:v< -32767?-32767:v;
}

// Latch both targets once per block. Bluetooth consumes its gain in its
// own mixer, so the host monitor never becomes a recording source.
static unsigned deck_local=4096,deck_remote=2048;
unsigned mdma_deck_b(void){return deck_remote;}

static unsigned deck_scale(int32_t *bus,unsigned frames,unsigned gain,unsigned target)
{
    for(unsigned i=0;i<frames;i++){
        if(gain<target)gain=target-gain>64?gain+64:target;
        else if(gain>target)gain=gain-target>64?gain-64:target;
        if(gain==4096 && target==4096)break;
        for(unsigned c=0;c<2;c++)
            bus[2*i+c]=(int32_t)(((int64_t)bus[2*i+c]*gain)>>12);
    }
    return gain;
}

static const int32_t *capture_render(int32_t *synth,unsigned frames,int32_t master)
{
    unsigned mode=capture_source;
    unsigned words=2*frames;
    unsigned position=creative_deck(),local=4096;
    if(position){
        deck_remote=((position-1)*2048+50)/100;
        local=4096-2*deck_remote;
    }else deck_remote=2048;
    if(position || deck_local!=4096){
        // Isolated sends remain selectable. SYNTH uses the original dry
        // signal. RADIO follows the crossfade without adding the synth.
        if(mode==CAP_RADIO){
            for(unsigned i=0;i<words;i++)isolated[i]=0;
            mdma_network_mix(isolated,frames,2048);
            deck_scale(isolated,frames,deck_local,local);
            deck_local=deck_scale(synth,frames,deck_local,local);
            mdma_bt_mix(isolated,frames);
            for(unsigned i=0;i<words;i++){
                synth[i]+=isolated[i];
                isolated[i]=capture_gain(isolated[i],master);
            }
            return isolated;
        }
        if(mode==CAP_SYNTH)
            for(unsigned i=0;i<words;i++)isolated[i]=capture_gain(synth[i],master);
        mdma_network_mix(synth,frames,2048);
        deck_local=deck_scale(synth,frames,deck_local,local);
        mdma_bt_mix(synth,frames);
        if(mode==CAP_MIX)return synth;
        if(mode==CAP_SILENT)for(unsigned i=0;i<words;i++)isolated[i]=0;
        return isolated;
    }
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
