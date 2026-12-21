/* SPDX-License-Identifier: GPL-3.0-only */
enum { SAMPLE_SOUND, SAMPLE_TRIM, SAMPLE_CHAOS, SAMPLE_STEPS, SAMPLE_CAPTURE };
static unsigned sample_bank,sample_step,sample_last=CREATIVE_LOOP;
static bool sample_focus,sample_capture_loop,sample_return_radio;
static const uint8_t sample_keys[]={0,2,4,6,7,9,11,12,14,16,18,19,21,23,24,26};
static const char *const sample_names[]={"LIVE","CAPTURE","LOOP","GRAIN","LORENZ","CLEAR"};
static const char *const sample_modes[]={"FREE","DERIVE","USER"};
static bool sample_list(void){return creative_ready() && sample_focus && (page==PAGE_HOME || page==PAGE_FX);}
static bool sample_editor(void){return page==PAGE_ADVANCED && advanced_detail && advanced_row==ADV_SAMPLER;}

static unsigned sample_list_count(void){return LAYER_COUNT+1u+!!creative_ready();}

static unsigned sample_mask(void)
{
    if(creative_bar() || sample_pattern.mode==SAMPLE_FREE)return 0;
    return sample_pattern.mode==SAMPLE_DERIVE?sample_pattern.derived:sample_pattern.hits;
}

static void sample_toggle(unsigned step)
{
    if(sample_pattern.mode!=SAMPLE_USER || creative_bar())return;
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
        unsigned bpm=qa_source && qa_running && qa_external_bpm?qa_external_bpm:groove_edits[active_city].bpm;
        if(bpm<60)bpm=60;else if(bpm>240)bpm=240;
        ok=creative_capture_bar(bpm,qa_source?qa_running:groove_enabled);
    }else ok=creative_action(action);
    if(!ok)panel_feedback(action==CREATIVE_CAPTURE?"PLAY RADIO FIRST":
        creative_bar()?"CHOP ONLY":"CAPTURE AUDIO FIRST");
    else if(creative_playing(action))sample_last=action;
    else{
        sample_pattern.solo=0;
        if(action==CREATIVE_CAPTURE){
            sample_last=CREATIVE_LOOP;
            sample_pattern.mode=SAMPLE_FREE;
        }
    }
}

static void sample_play(void)
{
    clear_armed=false;
    if(!creative_ready()){panel_feedback("CAPTURE AUDIO FIRST");return;}
    if(sample_pattern.solo || (creative_playing(creative_state()) &&
                              (creative_bar() || !sample_pattern.mode || groove_enabled || qa_running))){
        sample_apply(CREATIVE_LIVE);
    }else if(sample_pattern.mode && !creative_bar() && !groove_enabled && !qa_running && qa_source){
        panel_feedback("START MIDI CLOCK");
    }else{
        sample_apply(creative_bar()?CREATIVE_LOOP:sample_last);
        if(sample_pattern.mode && !creative_bar() && !groove_enabled && !qa_running)
            sample_pattern.solo=1;
    }
}

static void sample_change_mode(int32_t turn)
{
    if(sample_editor() && sample_bank==SAMPLE_STEPS && creative_bar())return;
    clear_armed=false;
    panel_event=0;
    sample_pattern.mode=panel_cycle(sample_pattern.mode,turn,3);
    if(!sample_pattern.mode)sample_pattern.solo=0;
}

static void sample_turn(unsigned k,int delta)
{
    clear_armed=false;panel_event=0;
    if(sample_bank==SAMPLE_CAPTURE)return;
    if(creative_bar()){
        if(k<2){
            unsigned i=k?CREATIVE_TONE:CREATIVE_MIX;
            creative_set(i,groove_adjust(creative_get(i),delta,0,127));
        }
        return;
    }
    if(sample_bank==SAMPLE_SOUND){
        if(k==0 || k==3 || sample_last!=CREATIVE_LOOP)
            creative_set(k,groove_adjust(creative_get(k),delta,0,127));
        return;
    }
    if(sample_bank!=SAMPLE_STEPS){
        unsigned i=4*sample_bank+k;
        creative_set(i,groove_adjust(creative_get(i),delta,0,creative_limit(i)));
    }else if(!k)sample_change_mode(delta);
    else if(sample_pattern.mode==SAMPLE_DERIVE && k==3)
        sample_pattern.variation=panel_cycle(sample_pattern.variation,delta,8);
    else if(sample_pattern.mode==SAMPLE_USER){
        volatile uint8_t *row=k==1?sample_pattern.slice:k==2?sample_pattern.pitch:sample_pattern.level;
        row[sample_step]=groove_adjust(row[sample_step],delta,0,k==1?15:k==2?24:127);
    }else panel_feedback("CHOOSE USER FOR STEP EDITS");
}

static void sample_open(unsigned bank)
{
    advanced_city_detail(ADV_SAMPLER);
    sample_bank=bank==SAMPLE_CAPTURE || !creative_ready()?SAMPLE_CAPTURE:
        creative_bar()?SAMPLE_TRIM:bank;
    clear_armed=false;panel_event=0;
    panel_show();
}
