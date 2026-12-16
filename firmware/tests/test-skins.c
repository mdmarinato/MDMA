/* SPDX-License-Identifier: GPL-3.0-only */
/* Run in fresh processes so that both performances start with identical DSP
 * and random state. Compare the actual PCM, navigation and serialized cities. */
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

int main(int argc,char **argv)
{
    assert(argc==2);
    bool change=!strcmp(argv[1],"switch");
    panel_defaults();
    groove_publish();
    assert(page==PAGE_HOME && prisma);
    panel_set_layers(GROOVE_ALL);
    snapshot(PAGE_HOME);
    if(change)tap(BTN_REC);
    assert(prisma!=change);
    panel_key(3);
    snapshot(PAGE_HOME);
    tap(BTN_HOME);snapshot(PAGE_STAGE);
    tap(BTN_HOME);snapshot(PAGE_MIX);
    tap(BTN_REC);assert(mix_calibration && prisma!=change);
    snapshot(PAGE_MIX);
    tap(BTN_REC);assert(!mix_calibration);
    tap(BTN_HOME);
    for(unsigned bank=0;bank<3;++bank){
        tap(BTN_FX);
        enc[ENC_KNOB1]=3;
        panel_scan_knobs();
        snapshot(PAGE_HOME);
    }
    tap(BTN_EDIT);snapshot(PAGE_EDIT);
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
    if(change)tap(BTN_REC);
    assert(prisma);
    snapshot(PAGE_HOME);
    return fflush(stdout)!=0;
}
