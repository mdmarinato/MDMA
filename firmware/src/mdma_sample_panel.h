/* SPDX-License-Identifier: GPL-3.0-only */
enum { SAMPLE_SOUND, SAMPLE_TRIM, SAMPLE_CHAOS, SAMPLE_STEPS, SAMPLE_CAPTURE };
static unsigned sample_bank,sample_step,sample_last=CREATIVE_LOOP;
static bool sample_focus,sample_capture_loop,sample_return_radio;
static uint8_t sample_chop_fx,sample_loop_tone;
static const uint8_t sample_keys[]={0,2,4,6,7,9,11,12,14,16,18,19,21,23,24,26};
static const char *const sample_names[]={"LIVE","CAPTURE","LOOP","GRAIN","LORENZ","CLEAR"};
static const char *const sample_chop_choices[]={"NORMAL","GRAIN","LORENZ"};
static const char *const sample_loop_choices[]={"AS IS","WARM","DARK"};
static const char *const sample_modes[]={"FREE","DERIVE","USER"};
static const char *const sample_playback_modes[]={"PUNCH","LOOP","BEAT"};
static bool sample_list(void){return sample_focus && (page==PAGE_FX || (mix_page() && !mix_calibration));}
static bool sample_editor(void){return page==PAGE_ADVANCED && advanced_detail && advanced_row==ADV_SAMPLER;}

enum { LIST_COUNT=LAYER_COUNT+POST_COUNT };

static unsigned sample_sound_mode(void)
{
    unsigned active=creative_state();
    return creative_playing(active)?active:sample_last;
}

static unsigned sample_mask(void)
{
    return sample_pattern.mode==SAMPLE_USER?sample_pattern.hits:0;
}

static void sample_toggle(unsigned step)
{
    if(sample_pattern.mode!=SAMPLE_USER)return;
    sample_step=step;
    sample_pattern.hits^=1u<<step;
    panel_event=0;
    panel_show();
}

static void sample_apply(unsigned action)
{
    if((action==CREATIVE_CLEAR || (action==CREATIVE_CAPTURE && creative_ready())) && !clear_armed){
        clear_armed=true;
        return;
    }
    clear_armed=false;
    bool ok;
    if(action==CREATIVE_CAPTURE && sample_capture_loop){
#if MDMA_BLE_INTEROP_LAB || MDMA_USB_LEAD_LAB
        unsigned bpm=qa_source?qa_tempo():groove_edits[active_city].bpm;
        if(qa_source && (bpm<60 || bpm>240)){
            panel_feedback(!bpm?"WAIT FOR MIDI TEMPO":"BAR NEEDS 60-240 BPM");
            return;
        }
#else
        unsigned bpm=qa_source && qa_running && qa_external_bpm?qa_external_bpm:groove_edits[active_city].bpm;
#endif
        if(bpm<60)bpm=60;else if(bpm>240)bpm=240;
        ok=creative_capture_setup(bpm,qa_source?qa_running:groove_enabled,sample_loop_tone);
    }else if(action==CREATIVE_CAPTURE){
        ok=creative_capture_setup(0,0,sample_chop_fx);
    }else ok=creative_action(action);
    if(!ok){
        const char *source=creative_input()==1?"PLAY BLUETOOTH AUDIO":creative_input()==2?
            "PLAY USB AUDIO":
#ifdef MDMA_NATIVE_UI_LAB
            mdma_native_ui_running()?"WAIT FOR NATIVE RADIO":
#endif
            "PLAY RADIO OR UDP FIRST";
        panel_feedback(action==CREATIVE_CAPTURE?source:creative_bar()?"CHOP ONLY":"CAPTURE AUDIO FIRST");
    }
    else if(creative_playing(action))sample_last=action;
    else{
        if(action!=CREATIVE_CAPTURE)sample_pattern.solo=0;
    }
}

static void sample_play(void)
{
    clear_armed=false;
    if(creative_state()==CREATIVE_CAPTURE){panel_feedback("OCT- CANCEL TAKE");return;}
    if(!creative_ready()){panel_feedback("CAPTURE AUDIO FIRST");return;}
    if(sample_pattern.solo || (creative_playing(creative_state()) &&
                              (!sample_pattern.mode || groove_enabled || qa_running))){
        if(sample_playback!=SAMPLE_PUNCH)sample_last=sample_sound_mode();
        sample_apply(CREATIVE_LIVE);
    }else if(sample_playback==SAMPLE_PUNCH){
        sample_pattern.mode=SAMPLE_FREE;
        if(!creative_punch())panel_feedback("CAPTURE AUDIO FIRST");
    }else if(sample_pattern.mode && !groove_enabled && !qa_running && qa_source){
        panel_feedback("START MIDI CLOCK");
    }else{
        sample_apply(creative_bar()?CREATIVE_LOOP:sample_last);
        if(sample_pattern.mode && !groove_enabled && !qa_running)
            sample_pattern.solo=1;
    }
}

static const char *sample_playback_label(void)
{
    return sample_playback_modes[sample_playback];
}

static void sample_choose_playback(int32_t turn)
{
    if(!turn || creative_state()==CREATIVE_CAPTURE)return;
    const unsigned next=panel_cycle(sample_playback,turn,SAMPLE_PLAYBACK_COUNT);
    clear_armed=false;panel_event=0;
    if(next==sample_playback){panel_show();return;}
    if(creative_playing(creative_state())){
        if(sample_playback!=SAMPLE_PUNCH)sample_last=sample_sound_mode();
        sample_apply(CREATIVE_LIVE);
    }
    sample_playback=next;
    sample_pattern.mode=next==SAMPLE_BEAT?sample_beat_mode:SAMPLE_FREE;
    sample_pattern.solo=0;
    panel_show();
}

static void sample_choose_format(int32_t turn)
{
    if(creative_state()==CREATIVE_CAPTURE || !turn)return;
    if((unsigned)turn&1u)sample_capture_loop=!sample_capture_loop;
    clear_armed=false;panel_event=0;panel_show();
}

static void sample_change_mode(int32_t turn)
{
    if(!creative_ready() || !sample_editor() || sample_bank!=SAMPLE_STEPS)return;
    clear_armed=false;
    panel_event=0;
    sample_pattern.mode=panel_cycle(sample_pattern.mode,turn,3);
    if(sample_pattern.mode){
        sample_beat_mode=sample_pattern.mode;
        sample_playback=SAMPLE_BEAT;
    }else{
        sample_pattern.solo=0;
        if(sample_playback==SAMPLE_BEAT)sample_playback=SAMPLE_LOOP;
    }
}

static int sample_mix_value(unsigned k)
{
    return k<2?(int)creative_get(k?CREATIVE_TONE:CREATIVE_MIX):
        (int)post_controls[POST_SAMPLE].eq[k==2?0:3]-EQ_FLAT;
}

static void sample_mix_turn(unsigned k,int delta)
{
    if(k<2){
        const unsigned i=k?CREATIVE_TONE:CREATIVE_MIX;
        creative_set(i,groove_adjust(creative_get(i),delta,0,127));
    }else{
        uint8_t *eq=&post_controls[POST_SAMPLE].eq[k==2?0:3];
        *eq=groove_adjust(*eq,delta,0,15);
    }
}

static void sample_turn(unsigned k,int delta)
{
    clear_armed=false;panel_event=0;
    if(sample_bank==SAMPLE_CAPTURE){
        /* Source and take treatment are latched during capture.
         * The crossfader changes monitoring only, not the recording. */
        if(k==3)creative_deck_set(groove_adjust(creative_deck(),delta,0,101));
        else if(creative_state()!=CREATIVE_CAPTURE){
            if(k==2)creative_input_set(groove_adjust(creative_input(),delta,0,2));
            else{
                uint8_t *style=k?&sample_loop_tone:&sample_chop_fx;
                if(sample_capture_loop==(k!=0))*style=panel_cycle(*style,delta,3);
                sample_capture_loop=k!=0;
            }
        }
        return;
    }
    if(creative_bar() && sample_bank!=SAMPLE_STEPS){sample_mix_turn(k,delta);return;}
    if(sample_bank==SAMPLE_SOUND){
        if(k==0 || k==3 || sample_sound_mode()!=CREATIVE_LOOP)
            creative_set(k,groove_adjust(creative_get(k),delta,0,127));
        return;
    }
    if(sample_bank!=SAMPLE_STEPS){
        unsigned i=4*sample_bank+k;
        creative_set(i,groove_adjust(creative_get(i),delta,0,creative_limit(i)));
    }else if(sample_pattern.mode==SAMPLE_DERIVE && k==3)
        sample_pattern.variation=panel_cycle(sample_pattern.variation,delta,8);
    else if(sample_pattern.mode==SAMPLE_USER){
        if(!k){
            uint16_t bit=1u<<sample_step;
            if(delta>0)sample_pattern.hits|=bit;
            else sample_pattern.hits&=~bit;
            return;
        }
        if(creative_bar() && k!=3)return;
        volatile uint8_t *row=k==1?sample_pattern.slice:k==2?sample_pattern.pitch:sample_pattern.level;
        row[sample_step]=groove_adjust(row[sample_step],delta,0,k==1?15:k==2?24:127);
    }else panel_feedback("CHOOSE USER FOR STEP EDITS");
}

static void sample_open(unsigned bank)
{
    advanced_city_detail(ADV_SAMPLER);
    sample_bank=bank==SAMPLE_CAPTURE || !creative_ready()?SAMPLE_CAPTURE:
        creative_bar() && bank!=SAMPLE_STEPS?SAMPLE_TRIM:bank;
    clear_armed=false;panel_event=0;
    panel_show();
}
