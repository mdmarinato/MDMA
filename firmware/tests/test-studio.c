/* SPDX-License-Identifier: GPL-3.0-only */
#define main panel_suite
#include "test-panel.c"
#undef main
#include <math.h>
static void check_render(void)
{
    unsigned peak=0;
    for(unsigned b=0;b<352;b++){
        int32_t pcm[512]={0};
        groove_audio(pcm,256,false);
        for(unsigned i=0;i<512;i++){
            assert(pcm[i]>=-32768 && pcm[i]<=32767);
            unsigned mag=pcm[i]<0?-pcm[i]:pcm[i];
            if(peak<mag)peak=mag;
        }
    }
    assert(peak>100);
}
int main(void)
{
    panel_defaults();
    panel_reset_city(0);
    studio[EU_PULSES]=5;studio[EU_LENGTH]=16;studio[EU_ROTATE]=3;
    panel_draft(0,1);
    const unsigned before=groove_patterns[0][0][0].hit[0];
    unsigned generated=before^draft.mask[0];
    assert(__builtin_popcount(generated)==5 && (generated&8));
    panel_draft(1,1);assert(draft.preview);
    panel_draft(2,1);assert(generated==(before^panel_kick[0][0]));
    undo_apply();assert(!panel_kick[0][0]);history_apply(true);assert(panel_kick[0][0]);
    for(unsigned n=0;n<8;n++){remember(UNDO_VARIATION,1,0);layer_variation[0][1]=n;}
    for(unsigned n=0;n<7;n++)undo_apply();
    assert(layer_variation[0][1]==1);
    for(unsigned n=0;n<6;n++)history_apply(true);
    assert(layer_variation[0][1]==7);
    uint32_t rng=groove_rng;
    routes[1][0]=(ModRoute){MOD_HOLD,MOD_PITCH,100,10};mod_mask=2;
    studio[MOD_SYNC]=1;groove_publish();
    mod_advance(0,256);int initial=mod_delta[1][MOD_PITCH];
    mod_advance(0,256);assert(initial==mod_delta[1][MOD_PITCH]);
    for(unsigned i=0;i<80;i++)mod_advance(0,256);
    assert(initial!=mod_delta[1][MOD_PITCH] && rng==groove_rng);
    int32_t impulse[512]={32000,-32000};
    studio[LIMITER]=2;delivery(impulse,256);
    assert(!impulse[0] && impulse[176]>27990 && impulse[176]<=28000);
    assert(impulse[177]==-impulse[176]);
    audio_lite=true;
    int32_t reduced[512]={32000,-32000};
    delivery(reduced,256);
    assert(!reduced[0] && reduced[176]==27000 && reduced[177]==-27000);
    audio_lite=false;
    for(unsigned i=0;i<STUDIO_COUNT;i++)studio[i]=studio_limit[i];
    groove_enabled=63;stage_enabled=true;
    for(unsigned path=1;path<=5;path++){
        studio[XY_PATH]=path;studio[BASS_MODEL]=path%3;
        studio[DUCK_SOURCE]=0;studio[DUCK_TARGET]=0;
        select_scene(0,path%4);groove_publish();check_render();
    }
    puts("Studio paths, Euclidean draft, history, sample and hold, limiter delay and peak stress passed");
}
