/* SPDX-License-Identifier: GPL-3.0-only */
/* Session modulation. The panel writes one route at a time. Only the audio
 * service advances the phases and envelopes. Units are signed control steps. */
#define MDMA_MOD_PITCH 1
#include "mdma_studio.h"
enum { MOD_OFF, MOD_SINE, MOD_TRI, MOD_ENV, MOD_VEL, MOD_HOLD, MOD_SOURCES };
enum { MOD_PITCH=8, MOD_TARGETS };
typedef struct { uint8_t source, target; int8_t depth; uint8_t rate; } ModRoute;
typedef struct { uint8_t a,d,s,r,curve,amount; } ModContour;
static volatile ModRoute routes[6][4];
static volatile ModContour contours[6];
static volatile unsigned mod_mask;
static volatile uint8_t mod_velocity[6],mod_event[6];
static int16_t mod_delta[6][MOD_TARGETS];
static int32_t pitch_offset[6];
static uint32_t mod_phase[6][4];
typedef struct { int level; unsigned stage, hold, event; bool gate; } Envelope;
static Envelope envelopes[6];

static void mod_defaults(void)
{
    for(unsigned l=0;l<6;l++){
        contours[l]=(ModContour){3,18,80,30,64,127};
        mod_velocity[l]=100;
        for(unsigned i=0;i<4;i++)routes[l][i].rate=10;
    }
}

static void mod_trigger(unsigned l,unsigned velocity)
{
    mod_velocity[l]=velocity>127?127:velocity;
    ++mod_event[l];
}

static int mod_curve(int x,int curve)
{
    return x+(curve-64)*x*(127-x)/(64*127);
}

static int mod_envelope(unsigned l,bool gate)
{
    Envelope *v=envelopes+l;
    const ModContour c=contours[l];
    if(v->event!=mod_event[l]){
        v->event=mod_event[l];
        v->hold=c.a+c.d+5u;
        v->stage=1;
    }
    if(v->hold){--v->hold;gate=true;}
    if(gate && !v->gate)v->stage=1;
    if(!gate)v->stage=0;
    v->gate=gate;
    const int peak=127*256;
    int goal=!gate?0:v->stage==1?peak:c.s*256;
    const int time=!gate?c.r:v->stage==1?c.a:c.d;
    const int step=peak/(1+time);
    const int delta=goal-v->level;
    v->level+=delta>step?step:delta< -step?-step:delta;
    if(v->stage==1 && v->level==peak)v->stage=2;
    return mod_curve(v->level>>8,c.curve)*c.amount/127;
}

static void mod_advance(unsigned held,unsigned frames)
{
    static unsigned last;
    const unsigned mask=mod_mask;
    if(!(mask|last))return;
    const unsigned sync=studio[MOD_SYNC];
    uint32_t synced_delta=0;
    if(sync){
        /* The same tempo and block length apply to all 24 routes. */
        const unsigned bpm=qa_source?qa_external_bpm:groove_command&255u;
        synced_delta=(uint32_t)(((uint64_t)frames*bpm<<32)/(60u*DAC_HZ*sync));
    }
    for(unsigned l=0;l<6;l++){
        if(!((mask|last)&(1u<<l)))continue;
        memset(mod_delta[l],0,sizeof mod_delta[l]);
        if(!(mask&(1u<<l))){pitch_offset[l]=0;continue;}
        const int env=mod_envelope(l,(held>>l)&1u);
        for(unsigned i=0;i<4;++i){
            const ModRoute r=routes[l][i];
            if(!r.source || !r.depth)continue;
            /* Rate in tenths of a Hz. Unsigned phase wraps once per cycle. */
            static unsigned cycle[6][4];
            uint32_t delta=frames*9739u*r.rate;
            if(sync && (r.source==MOD_HOLD || r.source==MOD_SINE || r.source==MOD_TRI))
                delta=synced_delta;
            mod_phase[l][i]+=delta;
            if(mod_phase[l][i]<delta)++cycle[l][i];
            const uint32_t phase=mod_phase[l][i];
            const int value=r.source==MOD_SINE?lead_sin(phase)/256:
                r.source==MOD_TRI?groove_triangle(phase)/256:r.source==MOD_ENV?env:
                r.source==MOD_HOLD?(int)(pattern_hash(cycle[l][i]*32+l*4+i)>>24)-128:mod_velocity[l];
            mod_delta[l][r.target]+=value*r.depth/127;
        }
        const int pitch=mod_delta[l][MOD_PITCH];
        pitch_offset[l]=(pitch>127?127:pitch< -127?-127:pitch)*60;
    }
    last=mask;
}

static uint32_t mod_pitch(unsigned l,uint32_t inc)
{
    const int offset=pitch_offset[l];
    return offset?inc+(int32_t)(((int64_t)inc*offset)>>16):inc;
}

static void strip_add(uint32_t target[2],unsigned param,int amount)
{
    const unsigned shift=(param&3u)*8;
    uint32_t *word=target+(param>>2);
    int value=(int)((*word>>shift)&127u)+amount;
    *word=(*word&~(255u<<shift))|((unsigned)(value<0?0:value>127?127:value)<<shift);
}

static void mod_mix(unsigned l,uint32_t target[2])
{
    for(unsigned k=0;k<8;++k){
        const int delta=mod_delta[l][k];
        if(!delta)continue;
        strip_add(target,k,delta);
    }
}
