/* SPDX-License-Identifier: GPL-3.0-only */
/* Host-only experiment. Includes the exact shipped scope; never linked to firmware. */
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <string.h>

static int16_t qa_clip16(int32_t value)
{
    return (int16_t)(value>32767?32767:value< -32768?-32768:value);
}
#include "../src/mdma_scope.c"

enum { N=SCOPE_N, B=SCOPE_BANDS, CASES=19, REPS=1024 };
static const double tau=6.283185307179586476925286766559;
static const unsigned bins[B]={1,2,3,5,8,12,18,27,40,60,90,135};
static const int coeff[B]={32766,32758,32746,32706,32610,32413,31972,30986,28899,24279,14733,-2811};
typedef struct { double re,im; } Complex;
static Complex fft[N],roots[N/2];
static volatile unsigned sink;
static uint64_t times[2][REPS];

static uint64_t ns(void)
{
    struct timespec t;
    if(clock_gettime(CLOCK_MONOTONIC,&t)) abort();
    return (uint64_t)t.tv_sec*1000000000u+(uint64_t)t.tv_nsec;
}
static int sample(unsigned i)
{
    int window=i<256?i:511-i;
    return scope.mono[i]*window/8192; /* match C signed truncation exactly */
}
static void setup(void)
{
    for(unsigned k=0;k<N/2;k++){
        roots[k].re=cos(tau*k/N);
        roots[k].im=-sin(tau*k/N);
    }
}
static void transform(void)
{
    unsigned j=0;
    for(unsigned i=0;i<N;i++){
        fft[j]=(Complex){sample(i),0};
        unsigned bit=N/2;
        while(bit && (j&bit)){ j^=bit; bit>>=1; }
        j^=bit;
    }
    for(unsigned len=2;len<=N;len*=2)
        for(unsigned off=0;off<N;off+=len)
            for(unsigned k=0;k<len/2;k++){
                Complex a=fft[off+k],b=fft[off+k+len/2],w=roots[k*(N/len)];
                double re=b.re*w.re-b.im*w.im,im=b.re*w.im+b.im*w.re;
                fft[off+k]=(Complex){a.re+re,a.im+im};
                fft[off+k+len/2]=(Complex){a.re-re,a.im-im};
            }
}
static Complex direct(double bin)
{
    Complex r={0,0};
    for(unsigned i=0;i<N;i++){
        double a=tau*bin*i/N;
        int x=sample(i);
        r.re+=x*cos(a);r.im-=x*sin(a);
    }
    return r;
}
static unsigned height(Complex c)
{
    double power=c.re*c.re+c.im*c.im;
    unsigned h=0;
    for(int64_t t=256;t<power && h<54;t+=t/2)h++;
    return h;
}
static void legacy(unsigned out[B])
{
    for(unsigned b=0;b<B;b++)out[b]=scope_band(b);
}
static void proposed(unsigned out[B])
{
    transform();
    for(unsigned b=0;b<B;b++)out[b]=height(fft[bins[b]]);
}
static uint32_t noise;
static int fixture(unsigned c,unsigned i)
{
    if(c==0)return 0;
    if(c==1)return 32767;
    if(c==2)return i&1?-32768:32767;
    if(c==3)return i==255?32767:0;
    if(c==4){noise^=noise<<13;noise^=noise>>17;noise^=noise<<5;return (int)(noise&65535)-32768;}
    if(c==5)return (int)lround(16000*sin(tau*10.5*i/N));
    if(c==6)return (int)lround(12000*sin(tau*5*i/N)+12000*cos(tau*60*i/N));
    return (int)lround(30000*cos(tau*bins[c-7]*i/N));
}
static void load(unsigned c)
{
    int32_t pcm[N*2];
    noise=0x7931u;
    memset((void *)&scope,0,sizeof scope);
    scope_active=true;
    for(unsigned i=0;i<N;i++)pcm[2*i]=pcm[2*i+1]=fixture(c,i);
    scope_capture(pcm,135);
    assert(scope.count==135);
    scope_capture(pcm+270,N-135);
    assert(scope.count==N);
    for(unsigned i=0;i<N;i++)assert(scope.mono[i]==pcm[2*i]);
    unsigned before=scope.peak[0];
    int32_t extra[]={-999999,999999};
    scope_capture(extra,1);
    assert(scope.count==N && scope.peak[0]==before);
}
static int compare_u64(const void *a,const void *b)
{
    uint64_t x=*(const uint64_t*)a,y=*(const uint64_t*)b;
    return (x>y)-(x<y);
}
int main(void)
{
    uint64_t start=ns();setup();uint64_t setup_ns=ns()-start;
    unsigned total=0,max_delta=0,max_frac_delta=0;
    double max_error=0;
    puts("case,legacy_vs_fft_bar_mismatches,max_bar_delta,max_legacy_vs_fractional_dft_delta");
    for(unsigned c=0;c<CASES;c++){
        unsigned a[B],b[B],mismatch=0,delta=0,frac_delta=0;
        load(c);legacy(a);proposed(b);
        /* Compare all 257 unique bins, including DC/Nyquist, to direct DFT. */
        for(unsigned k=0;k<=N/2;k++){
            Complex d=direct(k);
            double err=hypot(d.re-fft[k].re,d.im-fft[k].im);
            if(err>max_error)max_error=err;
            assert(err<1e-5);
            if(k>0 && k<N/2)assert(hypot(fft[k].re-fft[N-k].re,fft[k].im+fft[N-k].im)<1e-5);
        }
        assert(fabs(fft[0].im)<1e-5 && fabs(fft[N/2].im)<1e-5);
        if(c==0)for(unsigned k=0;k<B;k++)assert(a[k]==0 && b[k]==0);
        if(c==1)assert(hypot(fft[0].re,fft[0].im)>hypot(fft[1].re,fft[1].im));
        if(c==2)assert(fabs(fft[N/2].re)>fabs(fft[N/2-1].re));
        if(c>=7){
            unsigned k=bins[c-7];
            for(unsigned j=0;j<=N/2;j++)if(j!=k)assert(hypot(fft[k].re,fft[k].im)>=hypot(fft[j].re,fft[j].im));
        }
        for(unsigned k=0;k<B;k++){
            unsigned d=(unsigned)abs((int)a[k]-(int)b[k]);
            unsigned f=height(direct(N*acos(coeff[k]/32768.0)/tau));
            unsigned fd=(unsigned)abs((int)a[k]-(int)f);
            if(d)mismatch++;
            if(d>delta)delta=d;
            if(fd>frac_delta)frac_delta=fd;
        }
        total+=mismatch;if(delta>max_delta)max_delta=delta;
        if(frac_delta>max_frac_delta)max_frac_delta=frac_delta;
        printf("%u,%u,%u,%u\n",c,mismatch,delta,frac_delta);
    }
    /* Alternating order on identical ready frames; no fixture generation timed.
       FFT includes window/copy, full transform and all 12 bar mappings.
       Goertzel includes all 12 window loops. No audio ISR timing implied. */
    for(unsigned i=0;i<REPS;i++){
        unsigned out[B];load(i%CASES);
        for(unsigned j=0;j<2;j++){
            unsigned kind=(i+j)&1;start=ns();
            if(kind)proposed(out);else legacy(out);
            times[kind][i]=ns()-start;
            for(unsigned k=0;k<B;k++)sink+=out[k];
        }
    }
    printf("unique_bins_checked=%u max_fft_dft_abs_error=%.9g\n",CASES*(N/2+1),max_error);
    printf("bar_mismatches=%u/%u max_delta=%u max_legacy_fractional_delta=%u\n",total,CASES*B,max_delta,max_frac_delta);
    printf("fft_host_scratch_bytes=%zu roots_bytes=%zu setup_ns=%llu\n",sizeof fft,sizeof roots,(unsigned long long)setup_ns);
    for(unsigned i=0;i<2;i++){
        qsort(times[i],REPS,sizeof times[i][0],compare_u64);
        printf("%s n=%u median_ns=%llu p99_ns=%llu max_ns=%llu\n",i?"fft_double":"legacy",REPS,
        (unsigned long long)times[i][REPS/2],(unsigned long long)times[i][(99*REPS+99)/100-1],
        (unsigned long long)times[i][REPS-1]);
    }
    printf("sink=%u\n",sink);
}
