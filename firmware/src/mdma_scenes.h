/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>

/* Performance state only. The audio thread owns the cursor and consumes
 * edits on the existing 16-step downbeat (internal clock or USB/TRS). */
enum { FLOW_OFF, FLOW_WALK, FLOW_RANDOM, FLOW_COUNT };
static volatile unsigned flow_mode,flow_restart;
static volatile uint8_t flow_controls[4]={4,75,4,1};
static const uint8_t flow_low[4]={1,0,2,0}, flow_high[4]={16,100,4,127};

typedef struct {
    unsigned serial,city,anchor,scene,start;
} SceneFlow;
static unsigned flow_next(SceneFlow *f,unsigned bar,unsigned city,unsigned anchor)
{
    unsigned mode=flow_mode;
    if(!mode || !bar || f->serial!=flow_restart || f->city!=city || f->anchor!=anchor){
        *f=(SceneFlow){flow_restart,city,anchor,anchor,bar};
        return anchor;
    }
    unsigned age=bar-f->start, period=flow_controls[0];
    if(!age || age%period)return f->scene;
    /* Separate from the synth RNG, so edits and voice count don't affect
     * the decisions. A restart with the same seed repeats the phrase. */
    uint32_t x=(age/period)*0x9e3779b9u ^ (city+1)*0x85ebca6bu ^ flow_controls[3];
    x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;
    if(x%100>=flow_controls[1])return f->scene;
    unsigned count=flow_controls[2],offset=(f->scene+4-anchor)&3u;
    if(offset>=count)offset=0;
    else if(mode==FLOW_WALK){
        if(!offset)offset=1;
        else if(offset==count-1 || (x&(1u<<16)))--offset;
        else ++offset;
    }else offset=(offset+1+(x>>10)%(count-1))%count;
    return f->scene=(anchor+offset)&3u;
}
