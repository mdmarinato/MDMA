/* SPDX-License-Identifier: GPL-3.0-only */
/* Store the affected slot and shared sparse edits. Swap on undo/redo so
 * no whole-city snapshot ever overwrites a subsequent mixer edit. */
enum { UNDO_NONE, UNDO_STEP, UNDO_VARIATION };
typedef struct {
    unsigned kind,city,slot,layer,old,generation;
    StepShape shapes[LIVE_CAP];
    uint16_t masks[6];
} Gesture;
enum { HISTORY_DEPTH=6 };
static Gesture history[HISTORY_DEPTH];
static unsigned history_at,history_len;
static bool held_recorded;
static void capture(Gesture *entry,unsigned kind,unsigned layer,unsigned slot)
{
    Gesture undo={0};
    undo.kind=kind;undo.city=active_city;undo.generation=edit_generation;
    undo.slot=slot;undo.layer=layer;
    if(kind==UNDO_STEP){
        memcpy(undo.shapes,step_shapes,sizeof step_shapes);
        for(unsigned l=0;l<6;l++)undo.masks[l]=drum_edit_mask(active_city,l,slot);
    }else if(kind==UNDO_VARIATION)undo.old=layer_variation[active_city][layer];
    *entry=undo;
}
static void remember(unsigned kind,unsigned layer,unsigned slot)
{
    if(history_at && history[history_at-1].generation!=edit_generation)history_at=0;
    if(history_at==HISTORY_DEPTH){
        for(unsigned i=1;i<HISTORY_DEPTH;++i)history[i-1]=history[i];
        --history_at;
    }
    capture(&history[history_at++],kind,layer,slot);
    history_len=history_at;
}
static void history_apply(bool redo)
{
    if(redo?history_at==history_len:!history_at)return;
    unsigned at=redo?history_at:history_at-1;
    Gesture undo=history[at];
    if(edit_generation!=undo.generation){history_at=history_len=0;return;}
    if(undo.city!=active_city){panel_feedback("SELECT EDITED CITY");return;}
    capture(&history[at],undo.kind,undo.layer,undo.slot);
    history_at=redo?at+1:at;
    if(undo.kind==UNDO_VARIATION){
        layer_variation[active_city][undo.layer]=undo.old;
        groove_publish();
    }else{
        memcpy(step_shapes,undo.shapes,sizeof step_shapes);
        if(extra_steps())live_expand=true;
        panel_kick[active_city][undo.slot]=undo.masks[0];
        for(unsigned l=1;l<6;l++)panel_drum[active_city][l-1][undo.slot]=undo.masks[l];
        draft.preview=draft.ready=shape_full=false;
    }
    panel_feedback(redo?"REDO":"UNDO");
}
static void undo_apply(void){history_apply(false);}

/* Offer one explicit, audible starting point for a new envelope. Never
 * replace a configured route or change the sound just by opening ENV. */
static unsigned envelope_slot(unsigned layer)
{
    for(unsigned i=0;i<4;i++)
        if(routes[layer][i].source==MOD_ENV && routes[layer][i].depth)return i;
    return 4;
}

static void envelope_link(void)
{
    unsigned slot=envelope_slot(selected_layer);
    if(slot<4){
        lab_slot=slot;
        lab_tab=LAB_MATRIX;
    }else{
        for(slot=0;slot<4 && routes[selected_layer][slot].source!=MOD_OFF;slot++){}
        if(slot==4){panel_feedback("ROUTES FULL   LFO TO EDIT");return;}
        routes[selected_layer][slot]=(ModRoute){MOD_ENV,MIX_FLT,32,10};
        mod_mask|=1u<<selected_layer;
        lab_slot=slot;
        panel_feedback("LINKED TO FILTER");
    }
    panel_show();
}

static bool lab_uses_layer(void)
{
    /* The selection follows the player even when the tool acts on the mix. */
    return lab_tab==LAB_MATRIX || lab_tab==LAB_ENV || lab_tab==LAB_TUNE ||
        lab_tab==LAB_GROUPS || lab_tab==LAB_SCOPE;
}

/* The performance test is a view of the ISR counters. Keep the lifetime
 * overrun count intact for the device report and any external probes. */
static bool system_details;
static uint32_t test_late_base;
static uint32_t late_blocks(void)
{
#ifdef MDMA_TARGET
    return audio_timing.overruns;
#else
    return 0;
#endif
}
static void reset_audio_meter(void)
{
    test_late_base=late_blocks();
    mdma_audio_max_ticks=0;
}

static unsigned audio_headroom(unsigned ticks)
{
    const unsigned budget=256u*TICKS_PER_FRAME;
    return ticks>=budget?0u:(budget-ticks)*100u/budget;
}

static const char *quality_status(void)
{
    if(phase_relief==8)return "REDUCED EQ / PHASER OFF";
    if(compact_fx)return "REDUCED FX";
    if(drum_stride==4)return "DRUMS AT 11 KHZ";
    if(drum_stride==2)return "DRUMS AT 22 KHZ";
    return audio_lite?"REVERB OFF":"FULL QUALITY";
}

/* The compact banks and detailed editor write the same route and contour. */
static void edit_modulation(unsigned tab,unsigned k,int motion)
{
    const unsigned l=selected_layer;
    volatile ModContour *c=contours+l;
    if(tab==LAB_MATRIX){
        volatile ModRoute *r=&routes[l][lab_slot];
        if(k==0)r->source=panel_cycle(r->source,motion,MOD_SOURCES);
        if(k==1)r->target=panel_cycle(r->target,motion,MOD_TARGETS);
        if(k==2)r->depth=(int)groove_adjust(r->depth+127,motion,0,254)-127;
        if(k==3)r->rate=groove_adjust(r->rate,motion,1,120);
        unsigned active=0;
        for(unsigned i=0;i<4;i++)if(routes[l][i].source && routes[l][i].depth)active=1;
        mod_mask=(mod_mask&~(1u<<l))|(active<<l);
    }else if(tab==LAB_ENV){
        volatile uint8_t *v=k==0?&c->a:k==1?&c->d:k==2?&c->s:&c->r;
        *v=groove_adjust(*v,motion,0,127);
    }
}

static void lab_knobs(int sel)
{
    int bank=fm1_enc_take(ENC_PRESETS),opt=fm1_enc_take(ENC_ALGORITHM);
    if(bank && (lab_tab==LAB_ENV || lab_tab==LAB_MATRIX))editor_strip_turn(bank);
    else if(bank && lab_uses_layer())panel_select_layer(panel_layer_turn(selected_layer,bank));
    const unsigned l=selected_layer;
    volatile ModContour *c=contours+l;
    if(lab_tab==LAB_MATRIX)lab_slot=panel_cycle(lab_slot,sel,4);
    if(lab_tab==LAB_ENV && !editor_post){
        c->curve=groove_adjust(c->curve,sel,0,127);
        c->amount=groove_adjust(c->amount,opt,0,127);
    }
    if(lab_tab==LAB_TUNE)lab_pitch=panel_cycle(lab_pitch,sel,12);
    if(lab_tab==LAB_GROUPS && sel){panel_event=0;lab_scene=panel_cycle(lab_scene,sel,4);}
    if(lab_tab==LAB_STUDIO)studio_page=panel_cycle(studio_page,sel,STUDIO_COUNT/4);
    if(lab_tab==LAB_SYSTEM && sel)system_details=panel_cycle(system_details,sel,2);
    if(sel || opt || bank)panel_show();
    for(unsigned k=0;k<4;k++){
        int motion=fm1_enc_take(ENC_KNOB1+k);
        if(!motion)continue;
        if(lab_tab==LAB_MATRIX || lab_tab==LAB_ENV){
            if(editor_post){
                volatile uint8_t *value=&session_mod[editor_post-1][lab_tab==LAB_ENV?k:session_lfo_index(k)];
                *value=groove_adjust(*value,motion,0,127);
            }else edit_modulation(lab_tab,k,motion);
        }else if(lab_tab==LAB_TUNE && !k){
            cents[lab_pitch]=(int)groove_adjust(cents[lab_pitch]+50,motion,0,100)-50;
        }else if(lab_tab==LAB_GROUPS){
            if(k==0){
                scene_mutes[lab_scene]=motion>0?(64u|drum_mutes):0;
                panel_feedback(motion>0?"MUTES STORED":"MUTE GROUP CLEARED");
            }else if(k==1){
                if(scene_mutes[lab_scene]&64u){
                    drum_mutes=scene_mutes[lab_scene]&63u;
                    panel_feedback("MUTES RECALLED");
                }else panel_feedback("EMPTY GROUP   KNOB 1 RIGHT TO STORE");
            }
        }else if(lab_tab==LAB_STUDIO){
            unsigned param=studio_page*4+k;
            unsigned value=groove_adjust(studio[param],motion,0,studio_limit[param]);
            if(project_mode && (param==PHRASE_MODE || param==BASS_CYCLE) &&
               value>=4 && studio[param]<4){
                autosave_suspended=AUTO_NEW_PROJECT;
                save_current_city=false;
            }
            studio[param]=value;
        }else if(lab_tab==LAB_SYSTEM && (system_details || safe_boot)){
            continue;
        }else if(lab_tab==LAB_SYSTEM && k==1 && motion>0 && !project_mode){
            /* Opt in only. Require an explicit full save before autosave can
             * migrate an existing main slot. Restore MGR6 to switch back. */
            project_mode=live_expand=true;
            autosave_suspended=AUTO_NEW_PROJECT;
            save_current_city=false;
        }else if(lab_tab==LAB_SYSTEM && !k && !project_mode){
            if(motion>0 || !extra_steps())live_expand=motion>0;
        }
        panel_show();
    }
}
