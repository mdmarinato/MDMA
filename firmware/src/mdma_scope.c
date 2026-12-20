/* SPDX-License-Identifier: GPL-3.0-only */
/* One producer, one reader. The ISR stops touching a frame once published.
 * Only the display thread performs analysis. */
enum { SCOPE_N=512, SCOPE_BANDS=12 };
static volatile struct {
    unsigned count,peak[2];
    int16_t mono[SCOPE_N];
    int8_t side[SCOPE_N/4];
} scope;
static volatile bool scope_active;

static void scope_capture(const int32_t *pcm,unsigned frames)
{
    unsigned at=scope.count;
    if(at>=SCOPE_N)return;
    unsigned left=at?scope.peak[0]:0,right=at?scope.peak[1]:0;
    for(unsigned i=0;i<frames && at<SCOPE_N;++i){
        int l=qa_clip16(pcm[2*i]),r=qa_clip16(pcm[2*i+1]);
        if(!(at&3u))scope.side[at/4]=(int8_t)((l-r)/512);
        scope.mono[at++]=(int16_t)((l+r)/2);
        unsigned a=l<0?-l:l,b=r<0?-r:r;
        if(a>left)left=a;
        if(b>right)right=b;
    }
    scope.peak[0]=left;scope.peak[1]=right;
    scope.count=at;
}

static unsigned scope_trigger(void)
{
    for(unsigned i=1;i<=SCOPE_N-216;i++)
        if(scope.mono[i-1]<=0 && scope.mono[i]>0)return i;
    return 0;
}

/* Selected Goertzel bins with a triangular window. The magnitude bars are
 * relative to digital full scale. They are not calibrated analog meters. */
static unsigned scope_band(unsigned band)
{
    static const int16_t coeff[SCOPE_BANDS]={32766,32758,32746,32706,32610,32413,31972,30986,28899,24279,14733,-2811};
    int a=0,b=0;
    for(int i=0;i<SCOPE_N;i++){
        int window=i<256?i:511-i;
        int x=scope.mono[i]*window/8192;
        int y=x+(int)(((int64_t)coeff[band]*a)>>14)-b;
        b=a;a=y;
    }
    int64_t power=(int64_t)a*a+(int64_t)b*b-(((int64_t)coeff[band]*a*b)>>14);
    unsigned height=0;
    for(int64_t threshold=256;threshold<power && height<54;threshold+=threshold/2)height++;
    return height;
}
