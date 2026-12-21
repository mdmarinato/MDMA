/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include <stdint.h>

/* One RAM clip shared by Radio and UDP. Capture replaces the old take.
 * LIVE bypasses the clip without discarding it. */
enum { CREATIVE_LIVE, CREATIVE_CAPTURE, CREATIVE_LOOP, CREATIVE_GRAIN, CREATIVE_CLEAR };
enum { CREATIVE_MIX, CREATIVE_POSITION, CREATIVE_SIZE, CREATIVE_TONE, CREATIVE_KNOBS };
#if MDMA_NETWORK || defined(MDMA_CREATIVE_IMPLEMENTATION)
int creative_action(unsigned action);
unsigned creative_state(void);
int creative_ready(void);
unsigned creative_get(unsigned knob);
void creative_set(unsigned knob,unsigned value);
#else
/* The offline panel harness has no radio source or audio ISR. */
static unsigned creative_preview[CREATIVE_KNOBS]={96,0,64,127};
static inline int creative_action(unsigned action){return action==CREATIVE_LIVE || action==CREATIVE_CLEAR;}
static inline unsigned creative_state(void){return CREATIVE_LIVE;}
static inline int creative_ready(void){return 0;}
static inline unsigned creative_get(unsigned i){return i<CREATIVE_KNOBS?creative_preview[i]:0;}
static inline void creative_set(unsigned i,unsigned v){if(i<CREATIVE_KNOBS)creative_preview[i]=v>127?127:v;}
#endif

#ifdef MDMA_CREATIVE_IMPLEMENTATION
enum { CLIP_LEN=4096, CLIP_FADE=64 };
static int16_t clip_pcm[CLIP_LEN] __attribute__((aligned(4),section(".pool")));
static volatile unsigned clip_mode,clip_valid;
static volatile uint8_t clip_control[CREATIVE_KNOBS]={96,0,64,127};
static struct {
    unsigned cursor,sub,half,shift,start[2],voice,ramp;
    int sum,a,b,tone[2];
} clip;

unsigned creative_state(void){return clip_mode;}
int creative_ready(void){return clip_valid!=0;}
unsigned creative_get(unsigned i){return i<CREATIVE_KNOBS?clip_control[i]:0;}
void creative_set(unsigned i,unsigned v){if(i<CREATIVE_KNOBS)clip_control[i]=v>127?127:v;}

int creative_action(unsigned action)
{
    uint32_t mask=plat_lock();
    if(action>CREATIVE_CLEAR || (action==CREATIVE_CAPTURE && (!listening || !primed)) ||
       ((action==CREATIVE_LOOP || action==CREATIVE_GRAIN) && !clip_valid)){
        plat_unlock(mask);
        return 0;
    }
    if(action==CREATIVE_CAPTURE || action==CREATIVE_CLEAR)clip_valid=0;
    clip.cursor=clip.sub=clip.half=clip.voice=clip.ramp=0;
    clip.sum=clip.a=clip.b=0;
    clip_mode=action==CREATIVE_CLEAR?CREATIVE_LIVE:action;
    plat_unlock(mask);
    /* Once invalid, the ISR cannot touch the clip until the next capture. */
    if(action==CREATIVE_CLEAR)for(unsigned i=0;i<CLIP_LEN;i++)clip_pcm[i]=0;
    return 1;
}

/* Generate one 11.025 kHz mono sample. Loop overlaps its head and tail
 * to mask the seam. Two staggered grains have complementary triangular
 * windows. A new position is latched only at the silent end of a window. */
static inline int clip_next(unsigned mode)
{
    if(mode==CREATIVE_LOOP){
        unsigned i=clip.cursor;
        int a=clip_pcm[i];
        if(i>=CLIP_LEN-CLIP_FADE){
            unsigned t=i-(CLIP_LEN-CLIP_FADE);
            a+=((clip_pcm[t]-a)*(int)t)>>6;
        }
        clip.cursor=i+1==CLIP_LEN?CLIP_FADE:i+1;
        return a;
    }
    if(!clip.cursor){
        unsigned shift=6+((clip_control[CREATIVE_SIZE]*5u)>>7);
        unsigned pos=clip_control[CREATIVE_POSITION]*32u;
        /* Keep the full grain in the recording, even at the last position. */
        unsigned end=CLIP_LEN-(2u<<shift);
        if(pos>end)pos=end;
        if(!clip.half || clip.shift!=shift){
            clip.shift=shift;
            clip.half=1u<<shift;
            clip.start[0]=clip.start[1]=pos;
        }
        clip.voice^=1;
        clip.start[clip.voice]=pos;
    }
    unsigned i=clip.cursor;
    int a=clip_pcm[clip.start[clip.voice^1]+clip.half+i];
    int b=clip_pcm[clip.start[clip.voice]+i];
    clip.cursor=(i+1)&(clip.half-1);
    return a+(((b-a)*(int)i)>>clip.shift);
}

static inline void clip_process(unsigned mode,int *l,int *r,int wet,int tone)
{
    if(mode==CREATIVE_CAPTURE){
        /* Average both channels and four adjacent input frames. */
        clip.sum+=*l+*r;
        if(++clip.sub==4){
            clip_pcm[clip.cursor++]=(int16_t)(clip.sum>>3);
            clip.sub=0;
            clip.sum=0;
            if(clip.cursor==CLIP_LEN){
                clip.cursor=0;
                clip_valid=1;
                clip_mode=CREATIVE_LOOP;
            }
        }
    }else if(mode==CREATIVE_LOOP || mode==CREATIVE_GRAIN){
        if(!clip.sub){clip.a=clip.b;clip.b=clip_next(mode);}
        int x=clip.a+(((clip.b-clip.a)*(int)clip.sub)>>2);
        clip.sub=(clip.sub+1)&3u;
        if(clip.ramp<128)wet=wet*(int)++clip.ramp>>7;
        *l+=((x-*l)*wet)>>7;
        *r+=((x-*r)*wet)>>7;
    }
    if(tone<128){
        clip.tone[0]+=((*l-clip.tone[0])*tone)>>7;
        clip.tone[1]+=((*r-clip.tone[1])*tone)>>7;
        *l=clip.tone[0];*r=clip.tone[1];
    }
}
#endif
