/* SPDX-License-Identifier: GPL-3.0-only
 * Experimental causal 48 kHz anti-alias prefilter, not enabled in station.
 * 31-tap Hamming-windowed sinc, cutoff 20.5 kHz, symmetric Q15 coefficients
 * with exact DC sum. Group delay 15 input frames (0.3125ms). Hold initial
 * sample for prehistory; finite output keeps existing duration, so the
 * delayed final filter tail is intentionally not appended. Other rates
 * bypass exactly. No allocation or ISR work; qualify target time separately. */
#ifndef MDMA_NATIVE_RESAMPLE_ANTIALIAS_H
#define MDMA_NATIVE_RESAMPLE_ANTIALIAS_H
#include "resample.h"
enum { RAA_TAPS=31,RAA_DELAY=15,RAA_ABS_SUM=61736 };
static const int16_t raa_q15[16]={31,-9,-31,103,-208,320,-383,320,-57,-453,1206,-2133,3107,-3968,4561,27956};
_Static_assert(RAA_ABS_SUM*32768LL+16384<2147483647LL,"Q15 signed accumulator bound");
typedef struct {
    RadioResampler linear;
    int16_t history[2][RAA_TAPS],pending_frame[2];
    unsigned head,started,pending;
} RadioAA;
static inline int raa_begin(RadioAA *s,unsigned hz,unsigned channels)
{
    memset(s,0,sizeof *s);
    return rs_begin(&s->linear,hz,channels);
}
static inline int16_t raa_round(int32_t sum)
{
    int32_t v=(sum+(sum<0?-16384:16384))/32768;
    if(v>32767)v=32767;
    if(v<-32768)v=-32768;
    return (int16_t)v;
}
static inline int16_t raa_convolve(const int16_t h[RAA_TAPS],unsigned head)
{
    unsigned a=head,b=head+1==RAA_TAPS?0:head+1;
    int32_t acc=0;
    for(unsigned k=0;k<RAA_DELAY;k++){
        acc+=(int32_t)raa_q15[k]*((int32_t)h[a]+h[b]);
        a=a?a-1:RAA_TAPS-1;
        b=b+1==RAA_TAPS?0:b+1;
    }
    acc+=(int32_t)raa_q15[RAA_DELAY]*h[a];
    return raa_round(acc);
}
/* Prepare exactly once for each input frame even when downstream has
 * partially generated its interpolation interval but consumed no input. */
static inline void raa_prepare(RadioAA *s,const int16_t *p)
{
    if(!s->started){
        for(unsigned ch=0;ch<s->linear.channels;ch++)
            for(unsigned k=0;k<RAA_TAPS;k++)s->history[ch][k]=p[ch];
        s->started=1;
    }else s->head=s->head+1==RAA_TAPS?0:s->head+1;
    for(unsigned ch=0;ch<s->linear.channels;ch++){
        s->history[ch][s->head]=p[ch];
        s->pending_frame[ch]=raa_convolve(s->history[ch],s->head);
    }
    s->pending=1;
}
static inline size_t raa_push(RadioAA *s,const int16_t *p,size_t n,RsFrameSink sink,void *ctx)
{
    if(s->linear.hz!=48000)return rs_push(&s->linear,p,n,sink,ctx);
    if(s->linear.finishing||s->linear.finished||!sink||(!p&&n))return 0;
    size_t at=0;
    while(at<n){
        if(!s->pending)raa_prepare(s,p+at*s->linear.channels);
        if(!rs_push(&s->linear,s->pending_frame,1,sink,ctx))break;
        s->pending=0;++at;
    }
    return at;
}
static inline int raa_finish(RadioAA *s,RsFrameSink sink,void *ctx)
{
    if(s->pending)return 0;
    return rs_finish(&s->linear,sink,ctx);
}
#endif
