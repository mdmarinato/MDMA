/* SPDX-License-Identifier: GPL-3.0-only */
#define main integration_suite
#include "test-integration.c"
#undef main
#include <math.h>
/* Measure steady-state gain with a one-second window and integer Hz.
 * The first quarter second settles the fixed-point biquad. */
static double response(unsigned stride,unsigned type,unsigned corner,unsigned hz)
{
    unsigned rate=DAC_HZ/stride;
    VoiceFilter f={0};
    voice_filter_set(&f,type,filter_at_rate(corner,stride),46341);
    double energy=0;
    for(unsigned i=0;i<rate+rate/4;i++){
        int x=(int)(12000*sin(6.283185307179586*hz*i/rate));
        int y=voice_filter(&f,x);
        if(i>=rate/4)energy+=(double)y*y;
    }
    return sqrt(energy*2/rate)/12000;
}
static void tails(unsigned bank)
{
    unsigned city=bank<3?bank:3;
    if(city==3)city_recipe[3]=bank-2;
    unsigned late=0,end=0;
    int32_t silent[2]={0};
    for(unsigned i=0;i<=MIX_HZ*12;i++){
        int32_t pair[2]={0};
        mix_delay_send=i?0:16000;
        mix_room_send=i?0:16000;
        master_mix(city,MIX_HZ*3/4,silent,silent,silent,pair);
        for(unsigned c=0;c<2;c++){
            unsigned v=pair[c]<0?-pair[c]:pair[c];
            if(i>=3*MIX_HZ && v>late)late=v;
            if(i>=11*MIX_HZ && v>end)end=v;
        }
    }
    assert(tail_frames==0 && late>0 && end<40);
    unsigned stopped=delay_index;
    int32_t out[2]={0};
    master_mix(city,MIX_HZ*3/4,silent,silent,silent,out);
    assert(stopped==delay_index && out[0]==0 && out[1]==0);
    printf("Bank %02u tail peak after 3s %u last second %u\n",bank,late,end);
}
int main(void)
{
    panel_defaults();
    for(unsigned stride=1;stride<=4;stride*=2){
        for(unsigned type=0;type<2;type++){
            double last=type?0:1.1;
            for(unsigned hz=64;hz<DAC_HZ/(2*stride);hz*=2){
                double g=response(stride,type,1024,hz);
                assert(isfinite(g) && g<1.03 && (type?g+.005>=last:g<=last+.005));
                if(hz==1024)assert(g>.68 && g<.74);
                last=g;
            }
        }
        assert(filter_at_rate(18000,stride)==(stride==1?18000u:21000u));
    }
    assert(response(4,0,2200,1100)>.90 && response(4,0,2200,4400)<.2);
    assert(response(4,1,110,44)<.35 && response(4,1,110,440)>.90);
    for(unsigned bank=0;bank<FACTORY_COUNT+RECIPE_COUNT;bank++)tails(bank);
    puts("Filter sweeps at three rates and impulse tails across 19 banks passed");
    return 0;
}
