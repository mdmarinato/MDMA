/* SPDX-License-Identifier: GPL-3.0-only */
/* Optional strip effects at mixer rate. Leave the legacy path untouched
 * at zero. History belongs to a strip, never to the sequencer RNG. */
static int32_t strip_color(unsigned l,int32_t x,unsigned amount)
{
    static int32_t previous[6];
    int32_t high=x-previous[l];
    previous[l]=x;
    if(l==0)return x-high*(int32_t)amount/256;
    return qa_clip16(x+high*(int32_t)amount/256);
}

static void finish_pair(int32_t pair[2])
{
    static int32_t lows[2],highpass[2],last[2];
    const int mono=studio[MONO_LOW],hp=studio[HP_CUT],air=studio[AIR];
    const int trim=256-studio[TRIM];
    if(compact_fx){
        /* The emergency tier retains master attenuation on both channels. */
        pair[0]=pair[0]*trim/256;pair[1]=pair[1]*trim/256;
        return;
    }
    for(unsigned c=0;c<2;c++){
        int32_t x=qa_clip16(pair[c]);
        highpass[c]+=(x-highpass[c])*(hp*6)/11025;
        if(hp)x-=highpass[c];
        lows[c]+=(x-lows[c])/16;
        pair[c]=x;
    }
    int32_t side=(lows[0]-lows[1])*mono/254;
    for(unsigned c=0;c<2;c++){
        int32_t x=pair[c]+(c?side:-side);
        int32_t y=x+(x-last[c])*air/384;
        last[c]=x;
        pair[c]=y*trim/256;
    }
}

/* Final stereo guard after the full-rate dry drum residual. A linked
 * envelope holds the peak through the selected 44 or 88 frame delay. */
static void delivery(int32_t *pcm,unsigned frames)
{
    static int32_t ring[88][2],prev[2];
    static unsigned cursor,hold,env,delay;
    static uint32_t noise=7;
    const unsigned look=44u*studio[LIMITER];
    const bool smooth=studio[RECONSTRUCTION],dither=studio[DITHER];
    if(delay!=look){
        cursor=hold=env=0;delay=look;
        memset(ring,0,sizeof ring);
    }
    if(!look && !smooth && !dither)return;
    /* The real-time guard already limits each stereo pair before delivery.
     * Keep the requested delay and reserve a fixed 1.5 dB of headroom.
     * Skip the optional smoothing and dither until the guard releases. */
    if(audio_lite){
        if(!look)return;
        for(unsigned i=0;i<frames;i++,pcm+=2){
            int32_t l=pcm[0],r=pcm[1];
            pcm[0]=ring[cursor][0]*27>>5;
            pcm[1]=ring[cursor][1]*27>>5;
            ring[cursor][0]=l;ring[cursor][1]=r;
            if(++cursor==look)cursor=0;
        }
        return;
    }
    for(unsigned i=0;i<frames;i++,pcm+=2){
        unsigned pk=0;
        for(unsigned c=0;c<2;c++){
            int32_t x=pcm[c];
            if(smooth){pcm[c]=(x+prev[c])/2;prev[c]=x;}
            unsigned mag=pcm[c]<0?0u-(unsigned)pcm[c]:(unsigned)pcm[c];
            if(mag>pk)pk=mag;
        }
        if(pk>=env){env=pk;hold=look;}
        else if(hold)--hold;
        else env-=env/2048+(env!=0);
        int32_t gain=look && env>28000?(28000<<15)/env:32768;
        for(unsigned c=0;c<2;c++){
            int32_t x=pcm[c];
            if(look){x=ring[cursor][c];ring[cursor][c]=pcm[c];}
            int32_t rnd=0;
            if(dither && x){
                noise=noise*1664525u+1013904223u;
                rnd=(int32_t)(noise>>17)-(int32_t)(noise&32767u);
            }
            pcm[c]=qa_clip16((int32_t)(((int64_t)x*gain+16384+rnd)>>15));
        }
        if(look && ++cursor==look)cursor=0;
    }
}
