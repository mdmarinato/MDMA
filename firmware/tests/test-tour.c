/* SPDX-License-Identifier: GPL-3.0-only */
/* Exercise the compiled city banks, including cities that cannot all fit in
 * one set. Leave the transport running across each four-scene performance. */
#define main test_original_panel
#include "test-panel.c"
#undef main

/* FNV over numerical PCM words is endian-independent. The reference
 * runs use RC1 (4c4b00b) with the same deterministic timer and scenes. */
static uint32_t fingerprint=2166136261u;

static void play_scene(unsigned bank,unsigned scene)
{
    select_scene(active_city,scene);
    for(unsigned layer=0;layer<LAYER_COUNT;++layer){
        layer_variation[active_city][layer]=(bank+scene+layer)%8;
        panel_eq[active_city][layer][scene]=(bank+layer)%16;
        panel_fx[active_city][layer][scene]=32+(bank*7+layer)%96;
    }
    panel_publish();
    groove_publish();
    unsigned steps=0,previous=groove_step,peak=0;
    for(unsigned block=0;block<1000 && steps<16;++block){
        int32_t pcm[512]={0};
        groove_audio(pcm,256,false);
        if(previous!=groove_step){
            assert(groove_step==((previous+1)&15u));
            previous=groove_step;
            ++steps;
            assert(live_scene==scene && city_pattern_bank(playing_city)==bank);
        }
        for(unsigned i=0;i<512;++i){
            fingerprint=(fingerprint^(uint32_t)pcm[i])*16777619u;
            assert(pcm[i]>=-32768 && pcm[i]<=32767);
            unsigned magnitude=pcm[i]<0?-pcm[i]:pcm[i];
            if(magnitude>peak)peak=magnitude;
        }
    }
    assert(steps==16 && peak>0);
}

int main(int argc,char **argv)
{
    const bool guarded=argc==2 && !strcmp(argv[1],"guard");
    if(guarded)simulated_ticks_per_read=5200u*FM1_TICKS_PER_US;
    panel_defaults();
    city_count=FACTORY_COUNT+1;
    for(unsigned bank=0;bank<FACTORY_COUNT+RECIPE_COUNT;++bank){
        unsigned city=bank<FACTORY_COUNT?bank:FACTORY_COUNT;
        if(city==FACTORY_COUNT)city_recipe[city]=bank-FACTORY_COUNT+1;
        panel_reset_city(city);
        /* RC1 used each city's default swing. Recreate that setting through
         * the new global swing control to compare equivalent playback. */
        global_swing=city_swing[city];
        city_select(city,false);
        panel_set_layers(GROOVE_ALL);
        for(unsigned scene=0;scene<4;++scene)play_scene(bank,scene);
        if(guarded)assert(audio_lite && drum_stride==4 && compact_fx);
        else assert(!audio_lite && drum_stride==1 && !compact_fx);
        panel_set_layers(0);
        int32_t release[512]={0};
        groove_audio(release,256,false);
    }
    const uint32_t expected=guarded?0xff72fd1au:0xac5df08cu;
    if(fingerprint!=expected)
        fprintf(stderr,"Playback changed: %08x, expected %08x\n",fingerprint,expected);
    assert(fingerprint==expected);
    printf("RC1 PCM fingerprint matched %08x\n",fingerprint);
    printf("%s playback: %u city banks passed all four scenes with six layers, EQ, FX and live transitions\n",
           guarded?"Guarded":"Normal",(unsigned)(FACTORY_COUNT+RECIPE_COUNT));
}
