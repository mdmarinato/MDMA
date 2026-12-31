/* SPDX-License-Identifier: GPL-3.0-only
 * Fixed-point, streaming linear interpolation to MDMA's 44100 stereo.
 * No allocation, no per-block phase reset, no floating point.
 * First-order interpolation is not a full anti-alias filter: qualify
 * spectral quality before making this a shipping downsampler. */
#ifndef MDMA_RADIO_RESAMPLE_H
#define MDMA_RADIO_RESAMPLE_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
enum { RS_TARGET=44100 };
typedef int (*RsFrameSink)(void *,int16_t,int16_t);
typedef struct {
    unsigned hz,channels,primed,finishing,finished;
    uint32_t phase;
    int16_t left,right;
} RadioResampler;
static inline int rs_begin(RadioResampler *s,unsigned hz,unsigned channels)
{
    memset(s,0,sizeof *s);
    if(hz<8000||hz>48000||(channels!=1&&channels!=2))return 0;
    s->hz=hz;s->channels=channels;return 1;
}
static inline int16_t rs_lerp(int16_t a,int16_t b,uint32_t phase)
{
    /* phase is in [0, RS_TARGET]. With signed PCM16, the maximum
     * absolute rounded numerator is 65535*44100+22050 = 2890115550,
     * safely inside uint32_t but not int32_t. Round magnitude then
     * restore sign to match the original C signed division exactly. */
    if(phase==RS_TARGET)return b;
    int delta=(int)b-(int)a;
    uint32_t magnitude=(uint32_t)(delta<0?-delta:delta);
    uint32_t q=(magnitude*phase+RS_TARGET/2u)/RS_TARGET;
    return (int16_t)((int)a+(delta<0?-(int)q:(int)q));
}
/* Returns whole input frames consumed. A blocked sink may already have
 * accepted some interpolated outputs for the first unconsumed frame;
 * retry that same input frame. Phase records the next output, not the
 * beginning of the pair, avoiding duplication or discontinuity. */
static inline size_t rs_push(RadioResampler *s,const int16_t *p,size_t n,RsFrameSink sink,void *ctx)
{
    if(!s->hz||s->finishing||s->finished||!sink||(!p&&n))return 0;
    size_t at=0;
    while(at<n){
        int16_t l=p[at*s->channels],r=s->channels==2?p[at*2+1]:l;
        if(!s->primed){
            if(!sink(ctx,l,r))return at;
            s->primed=1;s->phase=s->hz;
        }else{
            while(s->phase<=RS_TARGET){
                if(!sink(ctx,rs_lerp(s->left,l,s->phase),rs_lerp(s->right,r,s->phase)))return at;
                s->phase+=s->hz;
            }
            s->phase-=RS_TARGET;
        }
        s->left=l;s->right=r;++at;
    }
    return at;
}
/* Finite-source EOF only. Extend the final frame over its one-sample
 * interval to produce ceil(input_frames*44100/input_rate) frames.
 * Do not call on Stop/retune: discard state, not flush old audio. */
static inline int rs_finish(RadioResampler *s,RsFrameSink sink,void *ctx)
{
    if(s->finished)return 1;
    if(!s->hz||!sink)return 0;
    s->finishing=1;
    if(s->primed){
        while(s->phase<RS_TARGET){
            if(!sink(ctx,s->left,s->right))return 0;
            s->phase+=s->hz;
        }
    }
    s->finished=1;return 1;
}
#endif
