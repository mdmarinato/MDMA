/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdlib.h>
#define main previous_panel_suite
#include "test-panel.c"
#undef main

static int32_t audio[512];
static void tick(unsigned n)
{
    qa_ticks=n;
    memset(audio,0,sizeof audio);
    groove_audio(audio,256,false);
}

static void performance(void)
{
    panel_defaults();groove_publish();
    page=PAGE_HOME;panel_set_layers(3);drum_mutes=21;
    for(unsigned elapsed=599;elapsed<=650;elapsed+=1+(elapsed==600?49:0)){
        press(BTN_REC);fm1_ms+=elapsed;panel_buttons(0,0);release(BTN_REC);
        assert(panel_skin==SKIN_FRACTAL && page==PAGE_HOME && !take_active);
    }
    const unsigned ordered[]={SKIN_PRISMA,SKIN_CLASSIC,SKIN_FRACTAL};
    for(unsigned i=0;i<sizeof ordered/sizeof *ordered;i++){
        page=PAGE_GLO;global_row=GLO_SKIN;enc[ENC_ALGORITHM]=-1;panel_scan_knobs();page=PAGE_HOME;
        assert(panel_skin==ordered[i] && groove_enabled==3 && drum_mutes==21);
    }
    press(BTN_HOME);press(BTN_HOME);press(BTN_REC);
    assert(page==PAGE_MIX_TOOLS && mix_tool==MIX_STORE_A);
    post_controls[POST_SAMPLE].mix[MIX_PAN]=31;
    post_controls[POST_VOCAL].fx[FX_REV]=91;
    press(BTN_OCT_UP);assert(snapshots[0].ready);
    post_controls[POST_SAMPLE].mix[MIX_PAN]=70;
    post_controls[POST_VOCAL].fx[FX_REV]=17;
    panel_mix[0][2][0]=85;drum_mutes=47;panel_set_layers(5);
    enc[ENC_SELECT]=2;panel_scan_knobs();press(BTN_OCT_UP);
    const unsigned voice_mode=vocal_mode, voice_command=vocal_command;
    const unsigned sample_state=creative_state();
    enc[ENC_SELECT]=-1;panel_scan_knobs();press(BTN_OCT_UP);
    assert(post_controls[POST_SAMPLE].mix[MIX_PAN]==31 && post_controls[POST_VOCAL].fx[FX_REV]==91);
    assert(vocal_mode==voice_mode && vocal_command==voice_command && creative_state()==sample_state);
    assert(drum_mutes==21 && groove_enabled==3 && panel_mix[0][2][0]==102);
    enc[ENC_SELECT]=2;panel_scan_knobs();press(BTN_OCT_UP);
    assert(drum_mutes==47 && groove_enabled==5 && panel_mix[0][2][0]==85);
    assert(post_controls[POST_SAMPLE].mix[MIX_PAN]==70 && post_controls[POST_VOCAL].fx[FX_REV]==17);
    assert(vocal_mode==voice_mode && vocal_command==voice_command && creative_state()==sample_state);
    press(BTN_REC);assert(page==PAGE_MIX);
    press(BTN_ARP);assert(page==PAGE_PERF && arp_on);
    panel_key(1);panel_key(5);panel_key(8);
    assert(panel_scene()==3);
    qa_source=qa_running=1;++qa_start_serial;
    for(unsigned i=1;i<=48;i++){
        tick(i);assert(live_scene==3 && panel_scene()==3);
    }
    panel_key(1);tick(49);assert(!live_scene && !panel_scene());
    page=PAGE_HOME;
    /* The panel follows each press. Audio keeps the bar and takes the last choice. */
    panel_key(3);assert(panel_scene()==1 && live_scene==0);
    panel_key(8);assert(panel_scene()==3 && live_scene==0);
    panel_key(5);assert(panel_scene()==2 && live_scene==0);
    for(unsigned i=50;i<=64;i++){tick(i);assert(!live_scene && panel_scene()==2);}
    tick(65);assert(live_scene==2 && panel_scene()==2);
    panel_key(1);assert(!panel_scene() && live_scene==2);
    page=PAGE_PERF;
    selected_layer=1;
    qa_running=0;arp_keys=5;arp_poll();
    assert(arp_waiting() && !arp_note && !key_gate[1]);
    qa_running=1;arp_poll();assert(arp_note && key_gate[1]);
    qa_running=0;arp_poll();assert(!arp_note && !key_gate[1]);
    qa_running=1;arp_poll();assert(arp_note && key_gate[1]);
    press(BTN_SEL);arp_poll();
    assert(!arp_on && !arp_keys && !arp_note && !key_gate[1]);
    assert(!(melody_midi_event[4]&127));
    press(BTN_SEL);assert(arp_on);
    arp_keys=5;arp_poll();
    assert(arp_note==57 && key_gate[1] && (melody_midi_event[4]&127)==57);
    fm1_ms=arp_off;arp_poll();assert(!key_gate[1] && !arp_note);
    fm1_ms=arp_due;arp_poll();assert(arp_note==60);
    arp_direction=1;arp_octaves=2;arp_step=0;fm1_ms=arp_due;arp_poll();assert(arp_note==72);
    press(BTN_ARP);arp_poll();
    assert(!arp_keys && !arp_note && !key_gate[1]);
    press(BTN_ARP);assert(arp_on);
    press(BTN_SEL);assert(!arp_on);
    press(BTN_ARP);press(BTN_ARP);assert(arp_on);
    press(BTN_HOME);arp_poll();assert(!arp_on);
    puts("Skin switch, A/B recall, manual scenes and ARP gate passed");
}

static void notes(void)
{
    page=PAGE_SEQ;held_seq_city=active_city=0;held_seq_variation=0;
    unsigned melodic[]={1,3,2,5};
    for(unsigned i=0;i<4;i++){
        held_seq_layer=seq_layer=melodic[i];
        held_seq_step=0;held_seq_at=fm1_ms;
        panel_seq_release(held_seq_key);
        assert(melody_value(0,seq_layer,0,0)>0);
        held_seq_step=0;held_seq_at=fm1_ms-300;
        enc[ENC_KNOB1]=3;panel_scan_knobs();panel_seq_release(held_seq_key);
        assert(melody_value(0,seq_layer,0,0)==(i?63:51));
        assert(melody_write(0,seq_layer,0,1,STEP_TIE));
        assert(melody_write(0,seq_layer,0,2,STEP_REST));
    }
    panel_set_layers(46);++qa_start_serial;
    for(unsigned i=0;i<3;i++){
        tick(i+1);
        for(unsigned lane=0;lane<4;lane++)
            assert((melody_midi_event[lane]&127)==(i==2?0:lane?63:51));
    }
    puts("Four note lanes, pitch edits, ties, rests and generated MIDI passed");
}

static void drums(void)
{
    drum_mutes=0;drum_live=0;memset(drum_pool,0,sizeof drum_pool);
    unsigned rule=rule_key(0,0,3,2);
    assert(rule_edit(rule,0,-100));drum_sequence(0,0,3,2,0,4000);assert(!drum_live);
    assert(rule_edit(rule,0,100) && rule_edit(rule,1,1) && rule_edit(rule,2,2));
    groove_bar=1;drum_sequence(0,0,3,2,0,4000);assert(!drum_live);
    groove_bar=2;drum_sequence(0,0,3,2,0,4000);assert(rolls[3].remaining==3);
    drum_sample_run(false);assert(drum_live==1 && roll_due==1333);
    for(unsigned i=1;i<=2666;i++)drum_sample_run(false);
    assert(!rolling && drum_live==1 && !rolls[3].remaining);
    drum_mutes=63;drum_mute_tails();
    for(unsigned i=0;i<70;i++)drum_sample_run(false);
    assert(!drum_live);
    assert(shape_set(lock_key(0,0,4),0,4));
    step_locks(0,0,4);assert(drum_lock[0]==4);
    groove_enabled=1;slew_ready=false;mixer_slew();
    assert(((heard_mix[0]>>16)&127)==88 && panel_mix[0][0][2]==64);
    step_locks(0,0,5);assert(!drum_lock[0]);
    uint8_t state[GROOVE_RECORD];groove_encode(state);memset(step_shapes,0,sizeof step_shapes);
    assert(groove_decode(state,sizeof state,true) && shape_index(rule)>=0);
    assert(melody_value(0,5,0,0)==63);
    state[SHAPE_START+6*shape_index(rule)+4]=4;
    assert(!groove_decode(state,sizeof state,false));
    assert(shape_set(step_key(0,0,3,1),1,-10));
    panel_drum[0][2][0]|=2;
    fill_queued=true;fill_length=16;qa_source=qa_running=0;
    groove_remaining=groove_step=groove_bar=0;
    for(unsigned i=0;i<330;i++){
        memset(audio,0,sizeof audio);groove_audio(audio,256,false);assert(!drum_live);
    }
    puts("Muted fills, early hits, shaker, hit rules, repeats, locks and invalid backup rejection passed");
}

static void display_gestures(void)
{
    page=PAGE_HOME;
    press(BTN_GLO);fm1_ms+=499;panel_render();assert(!help_visible);
    ++fm1_ms;panel_render();assert(help_visible);
    release(BTN_GLO);panel_render();assert(!help_visible && page==PAGE_HOME);
    press(BTN_EDIT);fm1_ms+=500;panel_buttons(0,0);panel_render();
    assert(!live_ready && !help_visible);
    unsigned original=layer_origin[active_city][selected_layer];
    enc[ENC_PRESETS]=1;panel_scan_knobs();panel_render();
    assert(!help_visible && layer_origin[active_city][selected_layer]!=original);
    release(BTN_EDIT);assert(page==PAGE_HOME);
    press(BTN_EDIT);fm1_ms+=500;release(BTN_EDIT);
    assert(page==PAGE_HOME); /* A delayed frame cannot turn a hold into a tap. */

    press(BTN_EDIT);press(BTN_FX);release(BTN_FX);release(BTN_EDIT);assert(page==PAGE_EDIT);
    unsigned layer=selected_layer;
    press(BTN_EDIT);enc[ENC_SELECT]=1;panel_scan_knobs();
    fm1_ms+=510;panel_render();release(BTN_EDIT);
    assert(page==PAGE_EDIT && selected_layer!=layer && !help_visible);

    press(BTN_GLO);release(BTN_GLO);global_row=GLO_RESET;global_confirmation=GLO_RESET+1;
    press(BTN_GLO);fm1_ms+=510;panel_render();release(BTN_GLO);
    assert(!help_visible && page==PAGE_GLO && global_confirmation==GLO_RESET+1);
    press(BTN_OCT_DOWN);assert(!global_confirmation);
    press(BTN_ARP);panel_key(1);assert(panel_scene()==0);
    panel_key(8);assert(panel_scene()==3);
    page=PAGE_MIX;press(BTN_REC);press(BTN_OCT_UP);
    assert(panel_event && !strcmp(panel_event,"MIX A STORED"));
    fm1_ms+=1900;panel_render();assert(!panel_event);
    press(BTN_OCT_UP);assert(panel_event);
    press(BTN_HOME);panel_render();assert(!panel_event);
    fm1_ms=UINT32_MAX-400u;
    panel_set_notice("CITY SAVED");panel_save_complete();
    fm1_ms+=1000;panel_render();assert(panel_notice);
    fm1_ms+=100;panel_render();assert(!panel_notice);
}

static void navigation(void)
{
    page=PAGE_HOME;selected_layer=1;
    qa_source=qa_running=0;
    panel_set_layers(3);
    press(BTN_HOME);assert(page==PAGE_STAGE && !map_static);
    assert(audible_bar(1,15)==1 && audible_bar(1,16)==2 && audible_bar(0,~0u)==1);
    press(BTN_REC);fm1_ms+=349;release(BTN_REC);
    assert(page==PAGE_LAB && lab_tab==LAB_SCOPE && !stage_enabled);
    press(BTN_HOME);press(BTN_HOME);
    press(BTN_REC);fm1_ms+=350;panel_buttons(0,0);
    assert(motion_menu && page==PAGE_STAGE && stage_enabled);
    unsigned city=active_city,layer=selected_layer;
    enc[ENC_SELECT]=2;enc[ENC_ALGORITHM]=3;enc[ENC_PRESETS]=1;
    for(unsigned k=0;k<4;k++)enc[ENC_KNOB1+k]=k+1;
    panel_scan_knobs();
    assert(active_city==city && selected_layer==layer && map_axis(XY_X)==2 && map_axis(XY_Y)==3);
    assert(axis_value(2,0,0x3712)==18 && axis_value(3,0,0x3712)==55);
    for(unsigned k=0;k<4;k++)assert(studio[XY_PATH+k]==k+1);
    release(BTN_REC);assert(!motion_menu && page==PAGE_STAGE && stage_enabled);
    for(unsigned i=0;i<6;i++)studio[motion_control[i]]=0;
    press(BTN_SEL);assert(map_static && stage_enabled && groove_enabled==3);
    press(BTN_REC);fm1_ms+=351;panel_buttons(0,0);
    press(BTN_HOME);release(BTN_REC);assert(!motion_menu && page==PAGE_MIX);
    press(BTN_HOME);press(BTN_HOME);
    press(BTN_HOME);assert(page==PAGE_MIX && !map_static);
    press(BTN_HOME);
    const unsigned bpm=groove_edits[active_city].bpm;
    panel_key(25);assert(mix_break && !qa_ready_mask);
    press(BTN_ARP);arp_keys=5;arp_poll();
    assert(!mix_break && !groove_enabled && key_gate[1]);
    press(BTN_OCT_UP);release(BTN_OCT_UP);arp_poll();
    assert(!key_gate[1] && selected_layer==4 && !tempo_direction);
    for(unsigned i=3;i<LIST_COUNT+2;i++){
        press(BTN_OCT_UP);release(BTN_OCT_UP);
        unsigned layer=list_layer(i%LIST_COUNT);
        if(layer<LAYER_COUNT)assert(!arp_target && selected_layer==layer);
        else assert(arp_target==(layer==LAYER_COUNT+POST_SAMPLE?ARP_SAMPLE:ARP_VOCAL));
    }
    assert(groove_edits[active_city].bpm==bpm);
    press(BTN_OCT_DOWN);assert(!selected_layer);
    arp_keys=0;arp_poll();assert(mix_break && !qa_ready_mask && !arp_note);
    const unsigned origin=active_city;
    enc[ENC_PRESETS]=1;panel_scan_knobs();
    assert(!selected_layer && active_city!=origin);
    enc[ENC_PRESETS]=-1;panel_scan_knobs();assert(active_city==origin);
    press(BTN_REC);assert(!fill_queued && panel_event);
    enc[ENC_ALGORITHM]=1;panel_scan_knobs();assert(perf_focus==PERF_FILL);
    fm1_ms+=2700;panel_render();assert(perf_focus==PERF_PLAY);
    press(BTN_SEL);assert(!arp_on && !learn_armed);
    press(BTN_GLO);release(BTN_GLO);global_row=GLO_MIDI;press(BTN_OCT_UP);assert(page==PAGE_MIDI);
    press(BTN_OCT_UP);fm1_ms+=4000;panel_render();assert(learn_armed);
    learned_cc[learn_target]=12;press(BTN_ENV);assert(!learn_armed && !learned_cc[learn_target]);
    press(BTN_HOME);arp_poll();panel_key(25);
    assert(qa_ready_mask==3 && groove_enabled==3 && !mix_break);
    press(BTN_ARP);press(BTN_REC);assert(fill_queued);
    press(BTN_REC);assert(!fill_queued);
    press(BTN_HOME);arp_poll();
}

static void quick_tools(void)
{
    page=PAGE_LAB;lab_tab=LAB_MATRIX;lab_slot=0;
    press(BTN_REC);fm1_ms+=349;release(BTN_REC);
    assert(lab_tab==LAB_ENV && !tool_menu);
    press(BTN_REC);fm1_ms+=350;panel_buttons(0,0);
    assert(tool_menu && tool_choice==LAB_ENV);
    enc[ENC_SELECT]=2;panel_scan_knobs();
    assert(tool_choice==LAB_GROUPS && lab_tab==LAB_ENV);
    release(BTN_REC);assert(!tool_menu && lab_tab==LAB_GROUPS);
    press(BTN_REC);fm1_ms+=400;panel_buttons(0,0);
    press(BTN_HOME);release(BTN_REC);
    assert(!tool_menu && page==PAGE_HOME && lab_tab==LAB_GROUPS);
    press(BTN_REC);press(BTN_HOME);fm1_ms+=700;release(BTN_REC);
    assert(page==PAGE_STAGE && rec_gesture==REC_IDLE);

    DrumMarks m;
    memset(step_shapes,0,sizeof step_shapes);
    assert(shape_set(step_key(1,4,2,7),0,5));
    assert(rule_edit(rule_key(1,4,2,7),0,-10));
    assert(rule_edit(rule_key(1,4,2,7),2,2));
    assert(shape_set(lock_key(1,4,8),0,3));
    drum_marks(&m,1,4);
    assert(m.velocity[2][7]==5 && m.probability[2]==128 && m.repeat[2]==128 && m.locks==256);
    drum_marks(&m,1,5); /* Rules span scenes, locks and velocity do not. */
    assert(!m.velocity[2][7] && m.probability[2]==128 && !m.locks);
    drum_marks(&m,0,4);
    assert(!m.probability[2] && !m.repeat[2] && !m.locks);
}

static void live_mix(void)
{
    active_city=0;queued_city=CITY_COUNT;
    qa_running=qa_source=0;
    panel_defaults();
    panel_set_layers(63);
    project_mode=live_expand=true;
    selected_layer=1;
    const unsigned views[]={PAGE_HOME,PAGE_STAGE,PAGE_MIX};
    uint8_t before[GROOVE_RECORD],after[GROOVE_RECORD];
    for(unsigned view=0;view<3;view++){
        page=views[view];knob_bank=view;
        assert(project_encode(before));
        press(BTN_FX);
        fm1_ms+=500;panel_buttons(0,0);panel_render();assert(live_ready && !help_visible);
        for(unsigned k=0;k<4;k++)enc[ENC_KNOB1+k]=5*(int)(k+1);
        panel_scan_knobs();panel_render();
        assert(gesture_active && !help_visible && fx_used);
        for(unsigned k=0;k<4;k++)assert(live_gesture[k]==20*(int)(k+1));
        for(unsigned l=0;l<6;l++){
            assert((mix_controls[l]>>16&127)==(l<2?69:74));
            assert((fx_controls[l]>>8&127)==(l<2?13:20));
            assert((fx_controls[l]&127)==(l<2?20:30));
            assert((fx_controls[l]>>24)==40);
            assert((mix_controls[l]&127)==102 && (mix_controls[l]>>8&127)==64);
        }
        assert(project_encode(after) && !memcmp(before,after,sizeof before));
        release(BTN_FX);
        assert(!gesture_active && !fx_held && page==views[view] && knob_bank==view);
        for(unsigned l=0;l<6;l++){
            assert(mix_controls[l]==pack_controls(panel_mix[0][l]));
            assert(fx_controls[l]==pack_controls(panel_fx[0][l]));
        }
    }
    /* A recorded FX scene still gets the temporary offsets. */
    page=PAGE_HOME;
    unsigned slot=fx_scene();
    scene_fx[0][slot][2]=0x80000006u;
    press(BTN_FX);enc[ENC_KNOB2]=10;panel_scan_knobs();
    slew_ready=false;mixer_slew();
    assert((heard_fx[2]&127)==6 && (heard_fx[2]>>8&127)==20);
    release(BTN_FX);
    slew_ready=false;mixer_slew();assert(heard_fx[2]==6 && scene_fx[0][slot][2]==0x80000006u);
    scene_fx[0][slot][2]=0;
    /* MIDI changes during a gesture become the new resting mix. */
    page=PAGE_HOME;
    press(BTN_FX);
    enc[ENC_KNOB1]=INT32_MIN;enc[ENC_KNOB2]=INT32_MAX;panel_scan_knobs();
    panel_mix[0][3][MIX_FLT]=37;panel_fx[0][3][FX_DLY]=110;
    panel_publish_layer(3);
    assert((mix_controls[3]>>16&127)==0 && (fx_controls[3]>>8&127)==127);
    release(BTN_FX);
    assert((mix_controls[3]>>16&127)==37 && (fx_controls[3]>>8&127)==110);
    /* Holding EDIT no longer applies performance offsets or writes to the mix. */
    assert(project_encode(before));
    press(BTN_EDIT);fm1_ms+=500;panel_buttons(0,0);
    enc[ENC_KNOB1]=9;panel_scan_knobs();
    assert(!live_ready && !gesture_active);release(BTN_EDIT);
    assert(project_encode(after) && !memcmp(before,after,sizeof before));
    /* SELECT before turning the live knobs still opens the explicit bank shortcut. */
    press(BTN_FX);enc[ENC_SELECT]=1;panel_scan_knobs();
    assert(fx_picker && !gesture_active);
    release(BTN_FX);assert(!fx_picker);
    press(BTN_FX);enc[ENC_KNOB1]=6;panel_scan_knobs();assert(gesture_active);
    press(BTN_HOME);assert(!gesture_active && page==PAGE_STAGE);
    enc[ENC_KNOB1]=8;panel_scan_knobs();assert(!gesture_active);
    release(BTN_FX);assert(page==PAGE_STAGE);
    press(BTN_FX);enc[ENC_KNOB4]=5;panel_scan_knobs();
    queued_city=1;++city_switch_serial;panel_city_poll();
    assert(active_city==1 && !gesture_active && fx_controls[3]==pack_controls(panel_fx[1][3]));
    release(BTN_FX);
    press(BTN_FX);enc[ENC_KNOB3]=8;panel_scan_knobs();press(BTN_PLAY);
    assert(!gesture_active);release(BTN_FX);
    press(BTN_FX);enc[ENC_KNOB2]=8;panel_scan_knobs();assert(gesture_active);
    qa_save_pending=true;arp_poll();assert(!gesture_active && !fx_held);
    qa_save_pending=false;
    /* Hardware polls the encoder queue before consuming button edges. */
    page=PAGE_HOME;
    assert(project_encode(before));
    panel_begin_fx();enc[ENC_KNOB1]=1;panel_scan_knobs();press(BTN_FX);
    assert(gesture_active && fx_used && live_gesture[0]==4);
    fm1_ms+=100;panel_render();
    enc[ENC_KNOB3]=2;panel_scan_knobs();assert(card_updates==(1u<<2));
    panel_buttons(1u<<BTN_SAVE,1u<<BTN_FX);
    assert(page==PAGE_SAVE && !gesture_active && !fx_held);
    assert(project_encode(after) && !memcmp(before,after,sizeof before));
    press(BTN_SAVE);assert(page==PAGE_HOME);
    qa_source=1;qa_running=1;
    press(BTN_FX);enc[ENC_KNOB2]=8;panel_scan_knobs();assert(gesture_active);
    qa_running=0;arp_poll();assert(!gesture_active);
    release(BTN_FX);qa_source=0;
    safe_boot=true;
    press(BTN_FX);enc[ENC_KNOB2]=4;panel_scan_knobs();assert(!gesture_active);
    release(BTN_FX);safe_boot=false;
    puts("Live TONE / ECHO / SPACE / DRIVE, clean save, MIDI refresh and cancellation passed");
}

static void recording_and_shortcuts(void)
{
    panel_defaults();qa_source=0;page=PAGE_HOME;selected_layer=1;
    active_city=playing_city=0;queued_city=CITY_COUNT;
    layer_variation[0][0]=layer_variation[0][1]=groove_edits[0].scene=0;
    panel_drum_position=3;panel_set_layers(3);history_at=history_len=0;
    memset(step_shapes,0,sizeof step_shapes);
    project_mode=live_expand=true;
    PatternClip clipboard=pattern_clip;
    assert(record_monitor);
    global_row=GLO_MONITOR;
    panel_adjust_global(1);
    assert(!record_monitor);
    direct_keys=0;
    const unsigned used=key_used,gate=key_gate[1],write=key_in,playing=groove_enabled;
    take_toggle();panel_play_key(2,1,1,72);
    assert(take.notes[3]==60 && !direct_keys && key_used==used && key_gate[1]==gate);
    assert(groove_enabled==playing);
    take_finish();assert(melody_value(0,1,0,3)==60);
    undo_apply();assert(!melody_value(0,1,0,3));
    selected_layer=0;
    take_toggle();panel_play_key(2,0,1,72);
    assert((take.hits[1]&8) && key_in==write && !direct_keys);
    take_toggle();panel_play_key(2,0,1,72);
    assert(!take_active && key_in==((write+1)&31) && direct_keys==2);
    keys_audio();direct_keys=0;
    panel_adjust_global(-1);assert(record_monitor);
    selected_layer=1;history_at=history_len=0;
    take_toggle();panel_play_key(2,1,1,72);
    assert(take.notes[3]==60 && key_gate[1] && direct_keys==2);
    key_release(2);direct_keys=0;take_toggle();
    press(BTN_REC);release(BTN_REC);assert(take_active);
    take_note(4,72);take_note(5,74);
    assert(take.notes[3]==62 && !melody_value(0,1,0,3));
    press(BTN_OCT_DOWN);release(BTN_OCT_DOWN);
    assert(!take_active && !history_at && !melody_value(0,1,0,3));
    press(BTN_REC);release(BTN_REC);take_note(5,74);
    panel_drum_position=7;take_note(3,71);press(BTN_OCT_UP);
    assert(!take_active && history_at==1 && melody_value(0,1,0,3)==62 && melody_value(0,1,0,7)==59);
    undo_apply();assert(!melody_value(0,1,0,3) && !melody_value(0,1,0,7));
    history_apply(true);assert(melody_value(0,1,0,3)==62);
    assert(!memcmp(&clipboard,&pattern_clip,sizeof clipboard));
    press(BTN_REC);release(BTN_REC);take_note(4,68);
    queued_city=1;press(BTN_OCT_UP);
    assert(!take_active && page==PAGE_HOME && melody_value(0,1,0,7)==59);
    queued_city=CITY_COUNT;
    selected_layer=0;
    PatternClip drums;
    read_pattern(&drums,0,false);
    unsigned step=0;
    while(step<16 && (drums.hits[0]&(1u<<step)))step++;
    assert(step<16);panel_drum_position=step;
    press(BTN_REC);release(BTN_REC);take_note(6,0);take_note(5,0);press(BTN_OCT_UP);
    PatternClip saved;
    read_pattern(&saved,0,false);
    assert(saved.hits[0]==(drums.hits[0]|(1u<<step)) && (saved.hits[5]&(1u<<step)));
    undo_apply();read_pattern(&saved,0,false);
    assert(!memcmp(drums.hits,saved.hits,sizeof drums.hits));
    selected_layer=1;
    memset(step_shapes,0,sizeof step_shapes);
    for(unsigned i=0;i<LIVE_CAP;i++)assert(shape_set(step_key(0,0,i/16,i%16),0,1));
    StepShape before[LIVE_CAP];memcpy(before,step_shapes,sizeof before);
    unsigned at=history_at;
    press(BTN_REC);release(BTN_REC);take_note(4,72);press(BTN_OCT_UP);
    assert(!take_active && history_at==at && !memcmp(before,step_shapes,sizeof before));
    assert(!strcmp(panel_event,"FULL / CLEAR STEP EDITS FIRST"));
    selected_layer=4;press(BTN_REC);release(BTN_REC);assert(!take_active);
    /* A temporary rhythm cannot leak a shape change into the project. */
    page=PAGE_SEQ;seq_layer=0;held_seq_step=held_seq_slot=held_seq_lane=0;
    held_seq_layer=held_seq_city=0;held_seq_at=fm1_ms;step_bank=0;
    panel_draft(0,1);fm1_ms+=300;
    enc[ENC_KNOB1]=3;panel_scan_knobs();press(BTN_REC);
    assert(draft.ready && history_at==at && !memcmp(before,step_shapes,sizeof before));
    held_seq_step=16;panel_draft(2,-1);
    /* Opening the envelope is passive. Linking needs a free route. */
    page=PAGE_HOME;selected_layer=1;
    for(unsigned i=0;i<4;i++)routes[1][i]=(ModRoute){MOD_ENV,MIX_FLT,0,10};
    ModRoute original[4];memcpy(original,(const void *)routes[1],sizeof original);
    press(BTN_EDIT);press(BTN_ENV);release(BTN_ENV);release(BTN_EDIT);
    assert(page==PAGE_LAB && lab_tab==LAB_ENV && listen_mask==63);
    press(BTN_SEL);assert(!memcmp(original,(const void *)routes[1],sizeof original));
    routes[1][2].source=MOD_OFF;press(BTN_SEL);
    assert(envelope_slot(1)==2 && routes[1][2].target==MIX_FLT);
    press(BTN_SEL);assert(lab_tab==LAB_MATRIX && lab_slot==2);
    press(BTN_LFO);assert(page==PAGE_HOME);
    puts("LIST takes, overdub, cancellation, undo, full memory, draft isolation and envelope linking passed");
}

static void midi_channel_release(void)
{
    /* Local ARP and a different port both own the same musical layer. */
    const unsigned usb=2,trs=18,usb_lead=4;
    key_press(ARP_KEY_ID,3,0,50);
    key_press(midi_key_id(usb_lead,0),3,0,100);
    key_release_midi_channel(usb_lead);
    assert(key_gate[3]==50);
    key_press(midi_key_id(usb,48),1,48,200);
    key_press(midi_key_id(trs,48),1,48,300);
    key_press(midi_key_id(trs,52),1,52,400);
    key_release_midi_channel(trs+1);
    assert(key_gate[1]==400 && key_used==4);
    key_release_midi_channel(trs);
    assert(key_gate[1]==200 && key_gate[3]==50 && key_used==2);
    key_release_midi_channel(trs);
    assert(key_gate[1]==200 && key_used==2);
    key_release_midi_channel(usb);
    assert(!key_gate[1] && key_gate[3]==50 && key_used==1);
    key_release(ARP_KEY_ID);
    assert(!key_gate[3] && !key_used);
}

int main(void)
{
    midi_channel_release();
    performance();notes();drums();quick_tools();navigation();
    /* Preserve quiet samples and channel balance across the new knee. */
    for(int x=0;x<=65536;x+=32){
        int32_t pair[]={-x,x/2};
        stereo_peak(pair);
        if(x<=24000)assert(pair[0]==-x && pair[1]==x/2);
        assert(pair[0]>=-32767 && pair[0]<=0 && abs(pair[0]+2*pair[1])<=1);
    }
    for(unsigned l=0;l<LAYER_COUNT;l++){
        const SendGain dry=send_gain(l,0),wet=send_gain(l,0x7f7f);
        assert(dry.room>=0 && dry.delay>=0);
        assert(wet.room>dry.room && wet.delay>dry.delay);
        assert(send_gain(l,0x7f7f0000).room==dry.room);
        assert(send_gain(l,0x7f7f0000).delay==dry.delay);
    }
    int32_t v[]={60000,-30000};stereo_peak(v);
    assert(v[0]<=32767 && v[0]>26214 && abs(v[0]+2*v[1])<=1);
    for(unsigned skin=0;skin<SKIN_COUNT;skin++){
        panel_skin=skin;
        display_gestures();
        for(page=PAGE_HOME;page<=PAGE_MIDI;page++){
            fm1_ms+=50;panel_dirty=true;panel_render();assert(!panel_dirty);
            press(BTN_GLO);fm1_ms+=500;panel_render();assert(help_visible);
            unsigned before=page;
            release(BTN_GLO);panel_render();assert(!help_visible && page==before);
        }
    }
    puts("Linked stereo knee and all pages on all three skins passed");
    live_mix();
    recording_and_shortcuts();
    return 0;
}
