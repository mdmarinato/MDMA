/* SPDX-License-Identifier: GPL-3.0-only */
#include <math.h>
#define main previous_panel_test
#include "test-panel.c"
#undef main

static void input(unsigned knob,int delta)
{
    enc[knob]=delta;
    panel_scan_knobs();
}

static void session(void)
{
    _Static_assert(GROOVE_RECORD==4072,"MGR6 size changed");
    uint8_t before[GROOVE_RECORD],after[GROOVE_RECORD];
    for(unsigned i=0;i<16;i++)assert(shape_set(step_key(0,0,0,i),0,1));
    assert(!shape_set(step_key(0,0,1,0),0,1));
    groove_encode(before);
    page=PAGE_LAB;lab_tab=LAB_SYSTEM;
    input(ENC_KNOB1,1);
    for(unsigned i=16;i<64;i++)assert(shape_set(step_key(0,0,i/16,i%16),0,1));
    assert(!shape_set(step_key(0,0,4,0),0,1));
    assert(extra_steps()==48);
    input(ENC_KNOB1,-1);
    assert(edit_capacity()==64);
    groove_encode(after);
    assert(!memcmp(before,after,sizeof after));
    assert(groove_decode(before,sizeof before,false) && extra_steps()==48);
    assert(groove_decode(before,sizeof before,true) && !extra_steps());
    input(ENC_KNOB1,-1);
    assert(edit_capacity()==16);
    memset(step_shapes,0,sizeof step_shapes);

    page=PAGE_SEQ;seq_layer=0;
    held_seq_step=2;held_seq_key=4;held_seq_slot=0;held_seq_city=active_city;
    held_seq_at=fm1_ms;
    panel_seq_release(4);
    assert(panel_kick[0][0]==4);
    press(BTN_REC);assert(!panel_kick[0][0]);
    press(BTN_SEL);assert(panel_kick[0][0]==4);
    press(BTN_REC);assert(!panel_kick[0][0]);
    input(ENC_ALGORITHM,2);assert(layer_variation[0][0]==2);
    press(BTN_REC);assert(!layer_variation[0][0]);
    page=PAGE_PERF;unsigned beforeScene=history_at;
    panel_key(5);assert(panel_scene()==2);
    panel_key(1);assert(panel_scene()==0 && history_at==beforeScene);
    page=PAGE_LAB;lab_tab=LAB_GROUPS;
    drum_mutes=21;input(ENC_KNOB1,1);drum_mutes=0;
    panel_set_layers(63);
    int32_t pair[512]={0};groove_audio(pair,256,false);
    assert(drum_mutes==21);
    input(ENC_KNOB1,-1);assert(!scene_mutes[0]);
    drum_mutes=0;
}

static void layer_navigation(void)
{
    const unsigned bpm=groove_edits[active_city].bpm;
    const unsigned order[]={0,1,4,2,3,5};
    page=PAGE_LAB;lab_slot=3;
    const unsigned pitch=lab_pitch,scene=lab_scene,city=active_city,mutes=drum_mutes;
    for(unsigned tab=0;tab<LAB_COUNT;tab++){
        lab_tab=tab;selected_layer=0;
        for(unsigned i=1;i<=6;i++){
            press(BTN_OCT_UP);fm1_ms+=400;release(BTN_OCT_UP);
            if((tab==LAB_ENV || tab==LAB_MATRIX) && i==6){
                assert(editor_post==POST_VOCAL+1);input(ENC_PRESETS,1);assert(editor_post==POST_SAMPLE+1);
                input(ENC_PRESETS,1);assert(!editor_post);
            }
            assert(selected_layer==(tab<=LAB_SCOPE?order[i%6]:0));
            assert(page==PAGE_LAB && lab_tab==tab && lab_slot==3);
        }
        press(BTN_OCT_DOWN);release(BTN_OCT_DOWN);
        if(tab==LAB_ENV || tab==LAB_MATRIX)input(ENC_PRESETS,-2);
        assert(selected_layer==(tab<=LAB_SCOPE?5:0));
        input(ENC_PRESETS,1);
        if(tab==LAB_ENV || tab==LAB_MATRIX)input(ENC_PRESETS,2);
        assert(selected_layer==0);
    }
    assert(lab_pitch==pitch && lab_scene==scene && active_city==city && drum_mutes==mutes);
    page=PAGE_SEQ;seq_layer=0;held_seq_step=16;
    press(BTN_OCT_DOWN);release(BTN_OCT_DOWN);
    assert(sample_editor());
    input(ENC_SELECT,1);assert(page==PAGE_SEQ && !seq_browse && !seq_layer);
    input(ENC_KNOB4,5);
    assert(seq_layer==5 && page==PAGE_SEQ && !selected_layer);
    held_seq_step=3;
    press(BTN_OCT_UP);release(BTN_OCT_UP);assert(seq_layer==5);
    held_seq_step=16;
    press(BTN_OCT_UP);release(BTN_OCT_UP);assert(page==PAGE_VOCAL_SEQ);
    press(BTN_SEQ);input(ENC_SELECT,1);assert(sample_editor());
    input(ENC_SELECT,1);release(BTN_SEQ);assert(page==PAGE_SEQ && !seq_layer);
    assert(!tempo_direction && groove_edits[active_city].bpm==bpm);
    input(ENC_KNOB4,6);assert(seq_browse && page==PAGE_VOCAL_SEQ);
    press(BTN_SEQ);release(BTN_SEQ);assert(vocal_list() && !seq_browse && !session_seq_hold);
    unsigned mode=vocal_mode;input(ENC_ALGORITHM,1);assert(mode!=vocal_mode);
    input(ENC_SELECT,1);assert(sample_list());input(ENC_SELECT,1);assert(!sample_focus && !vocal_focus);
    page=PAGE_GLO;global_row=GLO_SYSTEM;press(BTN_OCT_UP);assert(page==PAGE_LAB);
    press(BTN_OCT_DOWN);assert(page==PAGE_GLO && global_row==GLO_SYSTEM);
    lab_slot=lab_tab=0;
}

static void modulate(void)
{
    page=PAGE_EDIT;selected_layer=1;press(BTN_REC);
    assert(page==PAGE_LAB && lab_tab==LAB_MATRIX);
    input(ENC_KNOB1,MOD_VEL);input(ENC_KNOB2,2);input(ENC_KNOB3,127);
    key_press_velocity(2,1,36,1000000,41);keys_audio();
    mod_advance(2,256);
    assert(mod_delta[1][2]==41);
    uint32_t target[]={0x40404040,0};
    mod_mix(1,target);
    assert(target[0]==0x40694040);
    key_release(2);
    for(int i=-50;i<=50;i++){
        cents[0]=i;
        assert(fabs(groove_inc(24)/12740060.0-pow(2.0,i/1200.0))<.00001);
        assert(groove_inc(25)==3374406u*4);
    }
    cents[0]=0;
    press(BTN_REC);release(BTN_REC);assert(lab_tab==LAB_ENV);
    input(ENC_KNOB1,-127);input(ENC_KNOB2,-127);input(ENC_KNOB3,-16);
    input(ENC_KNOB4,-127);
    assert(mod_envelope(1,true)==127);
    assert(mod_envelope(1,true)==64);
    for(unsigned i=0;i<64;i++)mod_envelope(1,false);
    assert(!envelopes[1].level);
    for(unsigned l=0;l<6;l++){
        routes[l][0]=(ModRoute){MOD_SINE,MOD_PITCH,24,10};
        routes[l][1]=(ModRoute){MOD_TRI,MIX_PAN,-64,120};
        routes[l][2]=(ModRoute){MOD_ENV,MIX_FLT,60,10};
        routes[l][3]=(ModRoute){MOD_VEL,7,127,10};
        mod_trigger(l,100);
    }
    mod_mask=63;
    unsigned peak=0;
    for(unsigned n=0;n<512;n++){
        int32_t pcm[512]={0};
        groove_audio(pcm,256,false);
        for(unsigned j=0;j<512;j++){
            assert(pcm[j]>=-32768 && pcm[j]<=32767);
            if(pcm[j]>0 && (unsigned)pcm[j]>peak)peak=pcm[j];
        }
    }
    assert(peak>0 && mod_pitch(3,100000)!=100000);
    mod_mask=0;mod_advance(0,256);
    assert(mod_pitch(3,100000)==100000);
}

static void meters(void)
{
    int32_t samples[1024];
    for(unsigned i=0;i<512;i++){
        samples[2*i]=samples[2*i+1]=(int)(20000*cos(i*2*M_PI*12/512));
    }
    scope_capture(samples,256);scope_capture(samples+512,256);
    assert(scope.count==512 && scope.peak[0]==20000 && scope.peak[1]==20000);
    assert(scope_trigger()==33);
    for(unsigned b=0;b<12;b++)if(b!=5)assert(scope_band(5)>scope_band(b));
    for(unsigned i=0;i<1024;i++)samples[i]=INT32_MIN;
    scope.count=0;scope_capture(samples,512);
    assert(scope.peak[0]==32768 && scope_trigger()==0);
    for(unsigned b=0;b<12;b++)assert(scope_band(b)<=54);
    for(unsigned skin=0;skin<SKIN_COUNT;skin++){
        panel_skin=skin;
        for(lab_tab=0;lab_tab<LAB_COUNT;lab_tab++)panel_lab();
    }
}

int main(void)
{
    panel_defaults();groove_publish();
    session();layer_navigation();modulate();meters();
    page=PAGE_LAB;lab_tab=LAB_SCOPE;
    press(BTN_REC);release(BTN_REC);
    assert(lab_tab==LAB_STUDIO);
    input(ENC_KNOB1,200);assert(studio[DUCK_DEPTH]==127);
    input(ENC_KNOB1,-200);
    press(BTN_REC);release(BTN_REC);assert(lab_tab==LAB_LIVE);
    press(BTN_REC);release(BTN_REC);assert(lab_tab==LAB_MATRIX);
    press(BTN_GLO);release(BTN_GLO);
    input(ENC_SELECT,GLO_SYSTEM-(int)global_row);
    press(BTN_OCT_UP);release(BTN_OCT_UP);
    assert(page==PAGE_LAB && lab_tab==LAB_SYSTEM);
    press(BTN_REC);release(BTN_REC);
    assert(!tool_menu && lab_tab==LAB_SYSTEM && !system_details);
    const unsigned budget=256u*TICKS_PER_FRAME;
    assert(audio_headroom(0)==100 && audio_headroom(budget/2)==50);
    assert(audio_headroom(budget)==0 && audio_headroom(UINT32_MAX)==0);
    input(ENC_SELECT,1);assert(system_details);
    const bool mode=project_mode;
    input(ENC_KNOB2,1);assert(project_mode==mode);
    mdma_audio_max_ticks=budget;
    press(BTN_SEL);release(BTN_SEL);
    assert(page==PAGE_LAB && lab_tab==LAB_SYSTEM && !system_details && !mdma_audio_max_ticks);
    press(BTN_GLO);release(BTN_GLO);
    assert(page==PAGE_GLO && global_row==GLO_SYSTEM);
    memset(flash,0x55,sizeof flash);safe_boot=true;save_probe_boot();
    assert(!groove_save_ready);
    for(unsigned i=0;i<5;i++){
        save_kind=i;save_probe_poll(true);assert(!mdma_store_pending(&groove_store));
    }
    groove_autosave_boot();fm1_ms+=34000;groove_autosave();assert(!erases);
    puts("Lab: MGR6, 64 edits, undo, groups, tuning, 24 routes, scope and safe boot passed");
}
