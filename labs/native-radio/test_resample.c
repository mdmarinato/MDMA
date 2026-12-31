/* SPDX-License-Identifier: GPL-3.0-only */
#include "resample.h"
#include <assert.h>
#include <stdio.h>
enum { N=1137, MAX_FRAMES=N*6 };
typedef struct { int16_t p[MAX_FRAMES*2];size_t n;unsigned calls,block; } Output;
static int sink(void *arg,int16_t l,int16_t r)
{
    Output *o=arg;
    if(o->block&&++o->calls%7==0)return 0;
    assert(o->n<MAX_FRAMES);
    o->p[o->n*2]=l;o->p[o->n*2+1]=r;++o->n;return 1;
}
static int16_t input[N*2];
static Output base,split;
static void run(unsigned hz,unsigned channels)
{
    RadioResampler s;
    size_t total=0;
    for(unsigned i=0;i<N;i++){
        input[i*channels]=(int16_t)((int)(i%101)*600-30000);
        if(channels==2)input[i*2+1]=(int16_t)(30000-(int)(i%91)*650);
    }
    memset(&base,0,sizeof base);memset(&split,0,sizeof split);split.block=1;
    assert(rs_begin(&s,hz,channels));assert(rs_push(&s,input,N,sink,&base)==N);assert(rs_finish(&s,sink,&base));
    assert(rs_begin(&s,hz,channels));
    for(size_t i=0;i<N;){
        size_t n=N-i<37?N-i:37;
        size_t taken=rs_push(&s,input+i*channels,n,sink,&split);
        i+=taken;assert(++total<MAX_FRAMES);
    }
    while(!rs_finish(&s,sink,&split)){}
    assert(rs_finish(&s,sink,&split));
    assert(base.n==((uint64_t)N*RS_TARGET+hz-1)/hz&&base.n==split.n);
    assert(!memcmp(base.p,split.p,base.n*2*sizeof(int16_t)));
    for(size_t i=0;i<base.n;i++){
        if(channels==1)assert(base.p[i*2]==base.p[i*2+1]);
        if(hz==RS_TARGET){assert(base.p[i*2]==input[i*channels]);if(channels==2)assert(base.p[i*2+1]==input[i*2+1]);}
    }
    assert(!rs_push(&s,input,N,sink,&split));
    printf("resample %u Hz %u ch: %zu frames, split/backpressure bit-exact\n",hz,channels,base.n);
}
static int16_t original_lerp(int16_t a,int16_t b,uint32_t phase)
{
    int64_t num=(int64_t)((int)b-(int)a)*phase;
    return (int16_t)((int64_t)a+(num+(num<0?-(RS_TARGET/2):(RS_TARGET/2)))/RS_TARGET);
}
static void exact_arithmetic(void)
{
    uint64_t comparisons=0;
    /* Every signed PCM16 delta and all 32k/48k/16k/24k/8k/12k phases
     * (multiples of 100); the other MP3 rates use quarter/half/whole
     * endpoints, also checked at every integer phase below. */
    for(int d=-65535;d<=65535;d++){
        int16_t a=d<0?32767:-32768,b=(int16_t)(a+d);
        for(unsigned phase=0;phase<=RS_TARGET;phase+=100){
            assert(rs_lerp(a,b,phase)==original_lerp(a,b,phase));++comparisons;
        }
    }
    const int16_t edges[]={-32768,-32767,-1,0,1,32766,32767};
    for(unsigned i=0;i<sizeof edges/sizeof *edges;i++)
        for(unsigned j=0;j<sizeof edges/sizeof *edges;j++)
            for(unsigned phase=0;phase<=RS_TARGET;phase++){
                assert(rs_lerp(edges[i],edges[j],phase)==original_lerp(edges[i],edges[j],phase));++comparisons;
            }
    for(int d=-65535;d<=65535;d++){
        int16_t a=d<0?32767:-32768,b=(int16_t)(a+d);
        for(unsigned phase=11025;phase<RS_TARGET;phase+=11025){
            assert(rs_lerp(a,b,phase)==original_lerp(a,b,phase));++comparisons;
        }
    }
    printf("32-bit interpolation: %llu exact signed reference comparisons\n",(unsigned long long)comparisons);
}
int main(void)
{
    exact_arithmetic();
    unsigned rates[]={11025,22050,32000,44100,48000};
    for(unsigned i=0;i<sizeof rates/sizeof *rates;i++){run(rates[i],1);run(rates[i],2);}
    RadioResampler s;assert(!rs_begin(&s,0,1));assert(!rs_begin(&s,44100,3));
    assert(rs_lerp(-32768,32767,44100)==32767);
    assert(rs_lerp(32767,-32768,44100)==-32768);
    return 0;
}
