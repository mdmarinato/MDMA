/* SPDX-License-Identifier: GPL-3.0-only
 * Candidate uses only deterministic synthetic test tones and noise.
 * Compare actual fixed-point streaming functions, not a filter model. */
#include "resample_antialias.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
enum { N=48000,OUT=N*6 };
typedef struct{int16_t p[OUT*2];size_t n;unsigned block,calls;} Output;
static Output plain,filtered,split;
static int16_t input[N*2];
static int collect(void *ctx,int16_t a,int16_t b)
{
    Output *o=ctx;
    if(o->block&&++o->calls%7==0)return 0;
    assert(o->n<OUT);o->p[o->n*2]=a;o->p[o->n*2+1]=b;++o->n;return 1;
}
static void render(unsigned hz,unsigned channels,int blocking)
{
    RadioResampler r;RadioAA f;
    plain.n=filtered.n=split.n=0;split.calls=0;split.block=blocking;
    assert(rs_begin(&r,hz,channels)&&rs_push(&r,input,N,collect,&plain)==N&&rs_finish(&r,collect,&plain));
    assert(raa_begin(&f,hz,channels)&&raa_push(&f,input,N,collect,&filtered)==N&&raa_finish(&f,collect,&filtered));
    assert(raa_begin(&f,hz,channels));
    for(size_t i=0;i<N;){
        size_t n=N-i<73?N-i:73;
        size_t consumed=raa_push(&f,input+i*channels,n,collect,&split);
        i+=consumed;
    }
    while(!raa_finish(&f,collect,&split)){}
    assert(raa_finish(&f,collect,&split)&&!raa_push(&f,input,N,collect,&split));
    assert(plain.n==filtered.n&&filtered.n==split.n&&plain.n==((uint64_t)N*RS_TARGET+hz-1)/hz);
    assert(!memcmp(filtered.p,split.p,split.n*4));
    if(hz!=48000)assert(!memcmp(plain.p,filtered.p,plain.n*4));
}
static double db_ratio(void)
{
    double a=0,b=0;
    for(size_t i=1000;i<plain.n-1000;i++){
        double p=plain.p[i*2],f=filtered.p[i*2];a+=p*p;b+=f*f;
    }
    assert(a>0&&b>0);return 10*log10(b/a);
}
int main(void)
{
    int sum=raa_q15[15],abs_sum=raa_q15[15];
    for(unsigned k=0;k<15;k++){
        int v=raa_q15[k];sum+=2*v;abs_sum+=2*(v<0?-v:v);
    }
    assert(sum==32768&&abs_sum==RAA_ABS_SUM);
    /* Verify constant signed extremes and no mono/stereo mismatch. */
    for(unsigned i=0;i<N;i++){input[2*i]=-32768;input[2*i+1]=32767;}
    render(48000,2,1);
    assert(!memcmp(filtered.p,plain.p,plain.n*4));
    /* Random full-scale stereo exercises the signed accumulator and saturation. */
    uint32_t rng=1;
    for(unsigned i=0;i<N*2;i++){rng=rng*1664525u+1013904223u;input[i]=(int16_t)(rng>>16);}
    render(48000,2,1);render(44100,2,1);render(32000,2,1);render(8000,1,1);
    unsigned frequencies[]={1000,10000,18000,20000,23000,23500};
    double result[6];
    for(unsigned k=0;k<6;k++){
        for(unsigned i=0;i<N;i++)input[i]=(int16_t)lrint(18000*sin(2*3.141592653589793*frequencies[k]*i/48000));
        render(48000,1,1);result[k]=db_ratio();
        printf("%u Hz synthetic output RMS vs linear: %+.2f dB\n",frequencies[k],result[k]);
    }
    assert(fabs(result[0])<0.1&&fabs(result[1])<0.2&&fabs(result[2])<0.3);
    assert(result[3]<-2.5&&result[3]>-5.0);
    assert(result[4]<-38&&result[5]<-42);
    printf("31-tap candidate: DC exact, finite lengths and arbitrary backpressure exact; state %zu B host\n",sizeof(RadioAA));
}
