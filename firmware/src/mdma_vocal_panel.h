/* SPDX-License-Identifier: GPL-3.0-only */
static bool vocal_focus,vocal_typing;
static unsigned vocal_pick,vocal_len,vocal_step;
static char vocal_draft[VOCAL_CHARS+1],vocal_clipboard[VOCAL_CHARS+1];
static const char vocal_letters[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ -.";
enum { VOCAL_DONE=sizeof vocal_letters-1,VOCAL_DELETE };
static const char *const vocal_modes[]={"PUNCH","LOOP","BEAT"};
static const char *const vocal_labels[]={"PITCH","SPEED","CLARITY","LEVEL"};
static bool vocal_list(void){return vocal_focus && (page==PAGE_FX || (mix_page() && !mix_calibration));}
static void vocal_change_mode(int32_t turn)
{
    unsigned mode=panel_cycle(vocal_mode,turn,3);
    if(mode==vocal_mode)return;
    vocal_beat_on=false;
    vocal_mode=mode;
    vocal_send(SAY_STOP,0);
    panel_show();
}
static void vocal_toggle(void)
{
    if(vocal_mode==VOCAL_BEAT){
        vocal_beat_on=!vocal_beat_on;
        if(!vocal_beat_on)vocal_send(SAY_STOP,0);
    }else vocal_send(vocal_active==SAY_TEXT?SAY_STOP:SAY_TEXT,12);
}

#include "mdma_city_session.h"
static void vocal_seq_hit(unsigned step)
{
    if(vocal_mode!=VOCAL_BEAT)return;
    vocal_step=step;
    vocal_steps^=1u<<step;
    panel_event=0;
    panel_show();
}

static void vocal_edit(void)
{
    vocal_typing=true;
    vocal_load_draft(active_city);
    panel_show();
}

static void vocal_input(uint32_t b)
{
    if(!b)return;
    panel_event=0;
    if(b==(1u<<BTN_GLO)){
        panel_feedback("SEL APPLY   OCT- CANCEL BEFORE GLO");
    }else if(b&((1u<<BTN_OCT_DOWN)|(1u<<BTN_HOME))){
        sessions[active_city].editing=0;
        vocal_typing=false;
    }else if(b==(1u<<BTN_FX)){
        memcpy(vocal_clipboard,vocal_draft,sizeof vocal_clipboard);
        panel_feedback(vocal_len?"PHRASE COPIED":"CLIPBOARD CLEARED");
    }else if(b==(1u<<BTN_SEQ)){
        if(!vocal_clipboard[0])panel_feedback("COPY A PHRASE FIRST");
        else{
            memcpy(vocal_draft,vocal_clipboard,sizeof vocal_draft);
            vocal_len=0;while(vocal_draft[vocal_len])++vocal_len;
            panel_feedback("PASTED   SEL APPLY   OCT- CANCEL");
        }
    }else if(b==(1u<<BTN_REC)){
        vocal_len=0;vocal_draft[0]=0;
    }else if(b==(1u<<BTN_SEL) || (b==(1u<<BTN_OCT_UP) && vocal_pick==VOCAL_DONE)){
        unsigned i=0;
        while(vocal_draft[i] && (vocal_draft[i]<'A'||vocal_draft[i]>'Z'))++i;
        if(!vocal_draft[i])panel_feedback("ENTER A WORD FIRST");
        else{
            memcpy(vocal_text,vocal_draft,vocal_len+1);
            vocal_compile(vocal_text);
            sessions[active_city].editing=0;
            vocal_typing=false;
            vocal_send(SAY_TEXT,12);
        }
    }else if(b==(1u<<BTN_ENV) || (b==(1u<<BTN_OCT_UP) && vocal_pick==VOCAL_DELETE)){
        if(vocal_len)vocal_draft[--vocal_len]=0;
    }else if(b==(1u<<BTN_OCT_UP)){
        if(vocal_len==VOCAL_CHARS)panel_feedback("40 CHARACTERS MAXIMUM");
        else{vocal_draft[vocal_len++]=vocal_letters[vocal_pick];vocal_draft[vocal_len]=0;}
    }
    panel_show();
}

static void reader_knob(unsigned k);
static void vocal_knobs(int select)
{
    if(vocal_typing){
        if(select){
            vocal_pick=panel_cycle(vocal_pick,select,VOCAL_DELETE+1);
            panel_event=0;panel_show();
        }
        fm1_enc_take(ENC_ALGORITHM);
        panel_preset_only();
    }
    for(unsigned k=0;k<4;k++){
        int d=fm1_enc_take(ENC_KNOB1+k);
        if(!d)continue;
        if(vocal_typing)continue;
        if(page!=PAGE_VOCAL_SEQ){
            session_edit_tap=0;
            if(edit_held){edit_used=true;continue;}
        }
        if(session_fx_state==SESSION_FX_PENDING)session_fx_commit();
        reader_knob(k);
        if(page==PAGE_VOCAL_SEQ && vocal_mode==VOCAL_BEAT && !k)
            vocal_step_pitch[vocal_step]=(int8_t)(groove_adjust(12+vocal_step_pitch[vocal_step],d,0,24)-12);
        else if(page==PAGE_VOCAL_SEQ || !session_effect_turn(POST_VOCAL,k,d))
            vocal_control[k]=groove_adjust(vocal_control[k],d,0,127);
        panel_show();
    }
}
