/* SPDX-License-Identifier: GPL-3.0-only */
/* Run in fresh processes so that both performances start with identical DSP
 * and random state. Compare the actual PCM, navigation and serialized cities. */
#include <math.h>
#define main test_original_panel
#include "test-panel.c"
#undef main

static void snapshot(unsigned expected_page)
{
    panel_render();
    assert(page==expected_page);
    uint32_t state[]={page,selected_layer,knob_bank,drum_mutes,groove_enabled,
                      groove_step,groove_bar,mix_calibration,active_city};
    uint8_t save[GROOVE_RECORD]={0};
    groove_encode(save);
    assert(fwrite(state,sizeof state,1,stdout)==1);
    assert(fwrite(save,sizeof save,1,stdout)==1);
    bool heard=false;
    for(unsigned i=0;i<32;++i){
        int32_t pcm[512]={0};
        groove_audio(pcm,256,false);
        for(unsigned k=0;k<512;++k)heard|=pcm[k]!=0;
        assert(fwrite(pcm,sizeof pcm,1,stdout)==1);
        fm1_ms+=6;
    }
    assert(heard);
}

static void tap(unsigned key)
{
    press(key);
    release(key);
}

static double linear(double c)
{
    return c<=.04045?c/12.92:pow((c+.055)/1.055,2.4);
}

static double light(uint16_t c)
{
    return .2126*linear((c>>11)/31.)+.7152*linear((c>>5&63)/63.)+.0722*linear((c&31)/31.);
}

static void check_palettes(void)
{
    uint8_t before[GROOVE_RECORD],after[GROOVE_RECORD];
    groove_encode(before);
    double minimum=100;
    const unsigned saved_city=active_city;
    uint16_t vocal_ink[SKIN_COUNT],sample_ink[SKIN_COUNT];
    for(unsigned i=0;i<PALETTE_COUNT;i++){
        for(unsigned j=0;j<i;j++)assert(palettes[i].accent!=palettes[j].accent);
        if(i>=FACTORY_COUNT)city_recipe[3]=i-FACTORY_COUNT+1;
        assert(city_palette(i<FACTORY_COUNT?i:3)==&palettes[i]);
        display_palette=&palettes[i];
        active_city=i<FACTORY_COUNT?i:3;
        for(unsigned skin=0;skin<SKIN_COUNT;skin++){
            panel_skin=skin;
            uint16_t ink[]={display_palette->accent,PANEL_OFF,C_WHITE,ALERT};
            for(unsigned k=0;k<sizeof ink/sizeof ink[0];k++){
                double ratio=(light(ink[k])+.05)/(light(PANEL_ROW)+.05);
                if(ratio<minimum)minimum=ratio;
                assert(ratio>=4.5);
            }
            assert((light(display_palette->accent)+.05)/.05>=4.5);
            uint16_t vocal=list_ink(LAYER_COUNT+POST_VOCAL),sample=list_ink(LAYER_COUNT+POST_SAMPLE);
            if(i==0){vocal_ink[skin]=vocal;sample_ink[skin]=sample;}
            assert(vocal==vocal_ink[skin] && sample==sample_ink[skin] && vocal!=sample);
            assert((light(vocal)+.05)/.05>=4.5 && (light(sample)+.05)/.05>=4.5);
        }
    }
    for(unsigned skin=0;skin<SKIN_COUNT;skin++)
        for(unsigned other=0;other<skin;other++)
            assert(vocal_ink[skin]!=vocal_ink[other] && sample_ink[skin]!=sample_ink[other]);
    assert(!vocal_list_active()); /* A quiet Vocal row uses the standard idle fill. */
    panel_skin=SKIN_PRISMA;
    active_city=saved_city;
    city_recipe[3]=0;page=PAGE_GLO;global_row=GLO_PALETTE;
    enc[ENC_ALGORITHM]=2;panel_scan_knobs();
    assert(city_palette(0)==&palettes[1] && city_palette(2)==&palettes[1]);
    assert(list_ink(LAYER_COUNT+POST_VOCAL)==vocal_ink[SKIN_PRISMA]);
    groove_encode(after);assert(!memcmp(before,after,sizeof after));
    enc[ENC_ALGORITHM]=-2;panel_scan_knobs();
    assert(city_palette(0)==&palettes[0]);
    display_palette=palettes;page=PAGE_HOME;global_row=0;
    fprintf(stderr,"%d city palettes on all three skins, minimum text contrast %.2f:1\n",PALETTE_COUNT,minimum);
}

static void skin_cycle_from_glo(bool change)
{
    if(change){
        const unsigned last_page=page;
        page=PAGE_GLO;global_row=GLO_SKIN;
        enc[ENC_ALGORITHM]=-1;panel_scan_knobs();
        page=last_page;
    }
    fm1_ms+=620;
}

int main(int argc,char **argv)
{
    assert(argc==2);
    bool change=!strcmp(argv[1],"switch");
    panel_defaults();
    groove_publish();
    check_palettes();
    assert(page==PAGE_HOME && panel_skin==SKIN_PRISMA);
    panel_set_layers(GROOVE_ALL);
    snapshot(PAGE_HOME);
    skin_cycle_from_glo(change);
    assert(panel_skin==(change?SKIN_CLASSIC:SKIN_PRISMA));
    panel_key(3);
    snapshot(PAGE_HOME);
    tap(BTN_HOME);snapshot(PAGE_STAGE);
    tap(BTN_HOME);snapshot(PAGE_MIX);
    tap(BTN_SEL);assert(page==PAGE_MIX_TOOLS);
    enc[ENC_SELECT]=-1;panel_scan_knobs();tap(BTN_OCT_UP);
    assert(mix_calibration && panel_skin==(change?SKIN_CLASSIC:SKIN_PRISMA));
    snapshot(PAGE_MIX);
    tap(BTN_REC);assert(!mix_calibration);
    tap(BTN_HOME);
    for(unsigned bank=0;bank<3;++bank){
        fm1_ms+=FX_DOUBLE_MS+1;
        tap(BTN_FX);
        enc[ENC_KNOB1]=3;
        panel_scan_knobs();
        snapshot(PAGE_HOME);
    }
    press(BTN_EDIT);tap(BTN_FX);release(BTN_EDIT);snapshot(PAGE_EDIT);
    tap(BTN_HOME);
    tap(BTN_SEQ);
    panel_key(10);assert(drum_mutes==1);
    snapshot(PAGE_SEQ);
    panel_key(25);assert(!drum_mutes);
    tap(BTN_HOME);
    tap(BTN_ARP);snapshot(PAGE_PERF);
    tap(BTN_HOME);
    tap(BTN_GLO);snapshot(PAGE_GLO);
    tap(BTN_HOME);
    skin_cycle_from_glo(change);
    assert(panel_skin==(change?SKIN_FRACTAL:SKIN_PRISMA));
    snapshot(PAGE_HOME);
    skin_cycle_from_glo(change);
    assert(panel_skin==SKIN_PRISMA);
    snapshot(PAGE_HOME);
    return fflush(stdout)!=0;
}
