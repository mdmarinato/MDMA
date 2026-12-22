/* SPDX-License-Identifier: GPL-3.0-only */
/* All performance gestures are session-only. Neither skin owns input state. */
typedef struct {
    uint8_t mix[6][4],fx[6][4],eq[6][4];
    PostControls session[POST_COUNT];
    unsigned layers,mutes;
    bool ready;
} MixSnapshot;
static MixSnapshot snapshots[2];
static unsigned arp_key_index;
static enum {PERF_PLAY,PERF_FILL} perf_focus;
static bool arp_on;
static enum { ARP_SYNTH, ARP_VOCAL, ARP_SAMPLE } arp_target;
static unsigned arp_return,arp_city;
static uint32_t perf_until;
static unsigned direct_keys;
static uint8_t arp_direction,arp_rate=2,arp_octaves=1,arp_gate=65;
static unsigned arp_keys,arp_step,arp_note,arp_channel;
static uint32_t arp_due,arp_off;
enum { ARP_KEY_ID=1024 };

/* A quarter-turn should already be audible. Each gesture starts at zero,
 * independent of the active bank or the last encoder acceleration. */
static bool gesture_cancelled,gesture_running;
static void gesture_turn(unsigned knob,int32_t motion)
{
    fx_used=true;
    if(gesture_cancelled || safe_boot || qa_save_pending)return;
    if(motion>50)motion=50;
    if(motion< -50)motion=-50;
    int next=live_gesture[knob]+motion*4;
    live_gesture[knob]=next>100?100:next< -100?-100:next;
    if(gesture_active)card_updates|=1u<<knob;
    else panel_show();
    gesture_running=qa_running;
    gesture_active=true;
    panel_publish();
}

static void gesture_end(void)
{
    if(!gesture_active)return;
    gesture_active=false;
    gesture_cancelled=true;
    memset(live_gesture,0,sizeof live_gesture);
    panel_publish();
    panel_show();
}

static void mix_snapshot(unsigned slot,bool recall)
{
    MixSnapshot *s=&snapshots[slot];
    if(!recall){
        memcpy(s->mix,panel_mix[active_city],sizeof s->mix);
        memcpy(s->fx,panel_fx[active_city],sizeof s->fx);
        memcpy(s->eq,panel_eq[active_city],sizeof s->eq);
        memcpy(s->session,post_controls,sizeof s->session);
        s->layers=panel_recall_layers();s->mutes=drum_mutes;s->ready=true;
        panel_feedback(slot?"MIX B STORED":"MIX A STORED");
    }else if(s->ready){
        memcpy(panel_mix[active_city],s->mix,sizeof s->mix);
        memcpy(panel_fx[active_city],s->fx,sizeof s->fx);
        memcpy(panel_eq[active_city],s->eq,sizeof s->eq);
        memcpy(post_controls,s->session,sizeof s->session);
        drum_mutes=s->mutes;
        panel_publish();
        if(all_layers_break && mdma_session_muted)panel_edit_live_layers(s->layers);
        else panel_set_layers(s->layers);
        panel_feedback(slot?"MIX B RECALLED":"MIX A RECALLED");
    }else panel_feedback(slot?"MIX B IS EMPTY":"MIX A IS EMPTY");
}
static void performance_knobs(int select)
{
    int length=fm1_enc_take(ENC_ALGORITHM),preset=fm1_enc_take(ENC_PRESETS);
    if(select)arp_strip_turn(select);
    if(length)fill_length=groove_adjust(fill_length,length,1,16);
    if(preset)panel_turn_city(preset);
    if(length || preset || select){
        panel_event=0;
        perf_focus=length?PERF_FILL:PERF_PLAY;
        perf_until=fm1_ms+2600u;
        panel_show();
    }
    for(unsigned k=0;k<4;k++){
        int v=fm1_enc_take(ENC_KNOB1+k);
        if(!v)continue;
        perf_focus=PERF_PLAY;panel_event=0;
        if(!k)arp_direction=panel_cycle(arp_direction,v,3);
        if(k==1)arp_rate=groove_adjust(arp_rate,v,0,3);
        if(k==2)arp_octaves=groove_adjust(arp_octaves,v,1,3);
        if(k==3)arp_gate=groove_adjust(arp_gate,v,5,95);
        panel_show();
    }
}
static bool arp_waiting(void)
{
    return arp_on && qa_source && !qa_running;
}

static bool arp_resume_voice,arp_sample_hit;
static unsigned arp_resume_sample,arp_voice_cmd;
static bool arp_sample_gate;
static void arp_session_note(unsigned degree)
{
    int semitones=(int)lead_scale_degree(degree,harmonic_controls)-
        (int)lead_scale_degree(7,harmonic_controls);
    if(semitones>12)semitones=12;
    if(semitones< -12)semitones=-12;
    if(arp_target==ARP_SAMPLE){
        if(creative_ready() && creative_state()!=CREATIVE_CAPTURE){
            unsigned state=creative_state();
            if(arp_on && !arp_sample_hit && sample_playback!=SAMPLE_PUNCH && creative_playing(state))
                arp_resume_sample=state;
            if(creative_arp((unsigned)(60+semitones),arp_on)){
                arp_sample_hit=true;
                arp_sample_gate=arp_on;
            }
        }
    }else if(arp_target==ARP_VOCAL){
        if(arp_on && vocal_mode==VOCAL_LOOP && vocal_active==SAY_TEXT)arp_resume_voice=true;
        vocal_arp_held=arp_on;
        vocal_send(SAY_WORD|VOCAL_ARP_HIT,(unsigned)(12+semitones));
        arp_voice_cmd=arp_on?vocal_command:0;
    }
}

static void arp_poll(void)
{
    /* USB restore can take over while FX is held. Release edges are
     * deliberately ignored during flash writes, so disarm the hold here. */
    if(qa_save_pending){
        gesture_end();
        edit_held=fx_held=live_ready=fx_picker=false;
    }
    if(gesture_active && qa_source){
        if(gesture_running && !qa_running)gesture_end();
        gesture_running=qa_running;
    }
    /* Carry a sounding chord into sound design until its last key is
     * released. A fresh key outside ARP remains a direct performance. */
    if(page!=PAGE_PERF && (!arp_keys || !(page==PAGE_EDIT || page==PAGE_MIX ||
       (page==PAGE_LAB && lab_uses_layer()))))arp_on=false;
    if(arp_target && (page!=PAGE_PERF || active_city!=arp_city || qa_save_pending)){
        arp_on=false;arp_keys=0;
        if(page!=PAGE_PERF)arp_target=ARP_SYNTH;
    }
    if(qa_save_pending)direct_keys=0;
    if(!arp_on || qa_save_pending)arp_keys=0;
    /* Keep physically held keys while waiting for external transport.
     * A stop still releases the sounding voice and its MIDI note. */
    const bool play=arp_keys && !arp_waiting();
    /* ALL mutes the master as well as the parts. Audition only while
     * played, preserving the arrangement and the LIST recall mask. */
    if(all_layers_break)mix_break=!(play || direct_keys);
    if(arp_note && (!play || arp_channel!=selected_layer || (int32_t)(fm1_ms-arp_off)>=0)){
        key_release(ARP_KEY_ID);
        melody_midi_step(4,STEP_REST);
        arp_note=0;
    }
    if(!play || (int32_t)(fm1_ms-arp_off)>=0){
        if(arp_sample_gate){creative_arp_release();arp_sample_gate=false;}
        if(arp_voice_cmd){
            if(vocal_command==arp_voice_cmd)vocal_send(SAY_STOP,0);
            else arp_resume_voice=false;
            arp_voice_cmd=0;
        }
    }
    if(!play){
        vocal_arp_held=false;
        if(active_city==arp_city && !qa_save_pending && page!=PAGE_SAVE){
            if(arp_resume_voice && vocal_mode==VOCAL_LOOP && (vocal_command&3)==SAY_STOP)
                vocal_send(SAY_TEXT,12);
            if(arp_resume_sample && creative_ready() && creative_state()!=CREATIVE_CAPTURE)
                creative_action(arp_resume_sample);
        }
        arp_resume_voice=arp_sample_hit=false;arp_resume_sample=0;
        arp_step=0;arp_due=fm1_ms;return;
    }
    if((int32_t)(fm1_ms-arp_due)<0)return;
    unsigned notes[16],count=0;
    for(unsigned k=0;k<16;k++)if(arp_keys&(1u<<k))notes[count++]=k;
    unsigned total=count*arp_octaves,pos=arp_step%total;
    if(arp_direction==1)pos=total-1-pos;
    if(arp_direction==2 && total>1){
        pos=arp_step%(2*total-2);
        if(pos>=total)pos=2*total-2-pos;
    }
    arp_key_index=notes[pos%count];
    unsigned degree=arp_key_index+7*(pos/count);
    if(arp_target)arp_session_note(degree);
    else{
        unsigned pitch=lead_scale_degree(degree,harmonic_controls);
        arp_note=pitch+24;
        arp_channel=selected_layer;
        key_press(ARP_KEY_ID,selected_layer,degree,groove_inc(pitch));
        melody_midi_step(4,arp_note);
    }
    unsigned bpm=qa_source?qa_external_bpm:groove_edits[active_city].bpm;
    unsigned interval=(60000u/(bpm?bpm:132))>>arp_rate;
    arp_off=fm1_ms+interval*arp_gate/100;
    arp_due=fm1_ms+interval;
    ++arp_step;
}
