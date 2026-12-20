/* SPDX-License-Identifier: GPL-3.0-only */
static unsigned seq_current_slot(void){return groove_edits[active_city].scene+4u*layer_variation[active_city][0];}

/* Hold actual drum hits, not XOR edits tied to the source bank. Auto notes
 * remain relative to the destination. Nothing points into a live city. */
typedef struct {
    enum { CLIP_EMPTY, CLIP_DRUMS, CLIP_NOTES } kind;
    uint16_t hits[6];
    int8_t notes[16];
} PatternClip;
static PatternClip pattern_clip,take;
static unsigned take_city,take_layer,take_slot,take_variation,take_generation,take_origin;

static void read_pattern(PatternClip *clip,unsigned layer,bool preview)
{
    const unsigned city=active_city,variation=layer_variation[city][layer];
    if(layer){
        for(unsigned i=0;i<16;i++)clip->notes[i]=melody_value(city,layer,variation,i);
        clip->kind=CLIP_NOTES;
    }else{
        const unsigned slot=seq_current_slot();
        const GroovePattern *p=&groove_patterns[city_pattern_bank(layer_origin[city][0])][slot&3][variation];
        for(unsigned l=0;l<6;l++)
            clip->hits[l]=p->hit[l]^(preview?draft.mask[l]:drum_edit_mask(city,l,slot));
        clip->kind=CLIP_DRUMS;
    }
}

static void seq_copy(void)
{
    const bool preview=!seq_layer && draft_matches(active_city,seq_current_slot());
    read_pattern(&pattern_clip,seq_layer,preview);
    panel_feedback(seq_layer?"NOTES COPIED":preview?"NEW RHYTHM COPIED":"DRUM HITS COPIED");
}

/* Free all four destination groups before allocating any. A full pool can
 * still move the last edited group to the start of the variation. */
static bool seq_stage_notes(StepShape *next,unsigned city,unsigned variation,unsigned layer,const PatternClip *clip)
{
    const unsigned base=melody_key(city,layer,variation,0);
    const unsigned capacity=edit_capacity();
    memcpy(next,step_shapes,sizeof step_shapes);
    for(unsigned i=0;i<capacity;i++)
        if(next[i].key-base<4u)next[i]=(StepShape){0};
    unsigned at=0;
    for(unsigned group=0;group<4;group++){
        const int8_t *notes=clip->notes+group*4;
        if(!(notes[0]||notes[1]||notes[2]||notes[3]))continue;
        while(at<capacity && next[at].key)++at;
        if(at==capacity)return false;
        next[at].key=(uint16_t)(base+group);
        memcpy(next[at++].value,notes,4);
    }
    return true;
}

static bool apply_pattern(unsigned layer,const PatternClip *clip)
{
    const unsigned city=active_city, slot=seq_current_slot(), variation=layer_variation[city][layer];
    StepShape next[LIVE_CAP];
    uint16_t masks[6];
    bool changed=false;
    if(layer){
        for(unsigned i=0;i<16;i++)
            if(clip->notes[i]!=melody_value(city,layer,variation,i))changed=true;
        if(!seq_stage_notes(next,city,variation,layer,clip)){
            panel_feedback("FULL / CLEAR STEP EDITS FIRST");return false;
        }
    }else{
        const GroovePattern *p=&groove_patterns[city_pattern_bank(layer_origin[city][0])][slot&3][variation];
        for(unsigned l=0;l<6;l++){
            masks[l]=clip->hits[l]^p->hit[l];
            if(masks[l]!=drum_edit_mask(city,l,slot))changed=true;
        }
    }
    if(!changed){
        draft.ready=draft.preview=false;
        panel_feedback("PATTERN ALREADY MATCHES");return false;
    }
    if(project_mode){
        /* Both scratch buffers belong to the foreground service. Check
         * compressed size before changing live playback or undo history. */
        capture_project(project_work);
        if(layer)memcpy(project_work+SHAPE_START,next,sizeof next);
        else{
            uint8_t *row=project_work+8+city*GROOVE_CITY_BYTES;
            for(unsigned l=0;l<6;l++){
                unsigned offset=(l?115+64*(l-1):35)+2*slot;
                row[offset]=(uint8_t)masks[l];
                row[offset+1]=(uint8_t)(masks[l]>>8);
            }
        }
        if(!project_pack(stored_rows,project_work)){
            panel_feedback("PROJECT FULL / SIMPLIFY EDITS");return false;
        }
    }
    remember(UNDO_STEP,layer,slot);
    if(layer)memcpy(step_shapes,next,sizeof next);
    else{
        panel_kick[city][slot]=masks[0];
        for(unsigned l=1;l<6;l++)panel_drum[city][l-1][slot]=masks[l];
    }
    return true;
}

static void seq_paste(void)
{
    if(!pattern_clip.kind){panel_feedback("COPY A PATTERN FIRST");return;}
    if((pattern_clip.kind==CLIP_DRUMS)!=(seq_layer==0)){
        panel_feedback(seq_layer?"SELECT DRUMS":"SELECT A MELODIC LAYER");return;
    }
    if(draft.ready){panel_feedback("KEEP OR CANCEL NEW RHYTHM");return;}
    if(apply_pattern(seq_layer,&pattern_clip))panel_feedback("PASTED / RECORD TO UNDO");
}

/* LIST overdubs are isolated from the clipboard and the live project.
 * The audible step owns a key-down. Multiple drum lanes can share a step.
 * One melodic note fits per step, so the last press wins. */
static bool take_matches(void)
{
    return page==PAGE_HOME && !qa_save_pending && !safe_boot && groove_enabled &&
        active_city==take_city && active_city==playing_city && selected_layer==take_layer &&
        queued_city>=CITY_COUNT && edit_generation==take_generation &&
        layer_variation[take_city][take_layer]==take_variation &&
        layer_origin[take_city][take_layer]==take_origin && seq_current_slot()==take_slot &&
        panel_drum_position!=~0u && (panel_drum_position>>4)==take_slot;
}

static void take_toggle(void)
{
    if(take_active){take_active=false;panel_feedback("TAKE CANCELED");return;}
    if(selected_layer==4){panel_feedback("AMB HAS NO STEPS");return;}
    take_city=active_city;take_generation=edit_generation;
    take_layer=selected_layer;take_origin=layer_origin[take_city][take_layer];
    take_slot=seq_current_slot();take_variation=layer_variation[take_city][take_layer];
    if(!take_matches()){panel_feedback("START PLAY AND WAIT FOR THE BAR");return;}
    read_pattern(&take,take_layer,false);
    take_steps=0;take_active=true;panel_event=0;panel_show();
}

static void take_note(unsigned key,unsigned note)
{
    if(!take_active || !take_matches())return;
    const unsigned step=panel_drum_position&15u;
    /* The bass keyboard sounds one octave below the scale keyboard. */
    if(take_layer==1 && note>=36)note-=12;
    if(!take_layer)take.hits[key%6]|=1u<<step;
    else if(note>=24 && note<=96)take.notes[step]=(int8_t)note;
    else return;
    take_steps|=1u<<step;
    panel_show();
}

/* Record the event before deciding whether to audition this local key.
 * Keep outgoing MIDI and its matching release on the regular keyboard path. */
static void panel_play_key(unsigned key,unsigned layer,unsigned degree,unsigned note)
{
    take_note(degree,note);
    if(take_active && !record_monitor)return;
    direct_keys|=1u<<degree;
    key_press(key,layer,degree,groove_inc(note-24u));
}

static void take_finish(void)
{
    take_active=false;
    if(!take_matches() || !take_steps){panel_feedback("NO TAKE SAVED");return;}
    if(apply_pattern(take_layer,&take))panel_feedback("TAKE KEPT   SEQ THEN REC TO UNDO");
}

static void panel_draft(unsigned knob,int direction)
{
    const unsigned slot=seq_current_slot();
    panel_event=0;shape_full=false;
    if(knob==0){
        const GroovePattern *p=&groove_patterns[city_pattern_bank(layer_origin[active_city][0])][slot&3][slot>>2];
        draft.preview=false;draft.ready=false;draft.city=active_city;draft.slot=slot;
        for(unsigned l=0;l<6;++l){
            draft.mask[l]=drum_edit_mask(active_city,l,slot);
            unsigned length=studio[EU_LENGTH];
            if(length){
                if(l==studio[EU_LANE]){
                    unsigned hits=0,pulses=studio[EU_PULSES];
                    if(pulses>length)pulses=length;
                    for(unsigned i=0;i<16;i++){
                        unsigned pos=(i+16*length-studio[EU_ROTATE])%length;
                        if((pos*pulses)%length<pulses)hits|=1u<<i;
                    }
                    draft.mask[l]=p->hit[l]^hits;
                }
                continue;
            }
            if(l!=1 && l!=4)continue;
            unsigned hits=p->hit[l]^draft.mask[l],start=(fm1_ticks()>>(l+1))&15u;
            int on=-1,off=-1;
            for(unsigned j=0;j<16;++j){unsigned i=(start+j)&15u;
                if(hits&(1u<<i)){if(on<0)on=(int)i;}else if(off<0)off=(int)i;
            }
            if(off>=0){draft.mask[l]^=1u<<off;if(on>=0)draft.mask[l]^=1u<<on;}
        }
        draft.ready=true;
    }else if(!draft_matches(active_city,slot)){
        panel_feedback("TURN KNOB 1 TO GENERATE FIRST");
    }else{
        if(direction<0){
            draft.ready=draft.preview=false;
            panel_feedback("ORIGINAL RHYTHM");
        }else if(knob==1){
            if(qa_source && !qa_running){panel_feedback("START MIDI CLOCK");return;}
            if(!panel_mix[active_city][0][MIX_VOL]){panel_feedback("RAISE DRUM VOLUME");return;}
            if(drum_mutes==63){panel_feedback("ALL DRUMS MUTED");return;}
            draft.preview=false;
            draft.bars=(groove_enabled&GROOVE_DRUMS)?0:PREVIEW_WAIT;
            draft.preview=true;
        }
        else if(knob==2){
            PatternClip next;
            read_pattern(&next,0,true);
            if(apply_pattern(0,&next)){
                draft.ready=draft.preview=false;
                panel_feedback("RHYTHM APPLIED   REC UNDO");
            }
        }
    }
}
/* Editing VEL, TIME, ATK or REL on a step that is off switches the step on, so the edited hit is heard
 * without tapping the key a second time. */
static void panel_seq_activate_held(void)
{
    const unsigned slot=held_seq_slot, lane=held_seq_lane, bit=1u<<held_seq_step;
    const bool drafting=draft_matches(active_city,slot);
    const GroovePattern *g=&groove_patterns[city_pattern_bank(layer_origin[active_city][0])][slot&3][slot>>2];
    const uint16_t mask=g->hit[lane]^(drafting?draft.mask[lane]:drum_edit_mask(active_city,lane,slot));
    if(mask&bit)return;
    if(drafting)draft.mask[lane]^=bit;
    else if(lane)panel_drum[active_city][lane-1][slot]^=bit;
    else panel_kick[active_city][slot]^=bit;
}
static bool seq_held_valid(void)
{
    if(held_seq_step>=16 || held_seq_layer!=seq_layer || held_seq_city!=active_city)return false;
    return seq_layer?held_seq_variation==layer_variation[active_city][seq_layer]:held_seq_slot==seq_current_slot();
}
static void remember_held(void)
{
    if(!held_recorded && !draft_matches(active_city,held_seq_slot)){
        remember(UNDO_STEP,seq_layer,held_seq_slot);
        held_recorded=true;
    }
}
static void edit_note(unsigned knob,int motion)
{
    int value=melody_value(active_city,seq_layer,held_seq_variation,held_seq_step);
    int note=value>0?value:seq_layer==1?48:60;
    if(knob==0 || knob==2)note=groove_adjust(note,motion*(knob==2?12:1),24,96);
    if(knob==1){
        int modes[]={STEP_AUTO,note,STEP_REST,STEP_TIE};
        unsigned mode=value>0?1:value==STEP_REST?2:value==STEP_TIE?3:0;
        note=modes[panel_cycle(mode,motion,4)];
    }else if(knob==3)note=STEP_AUTO;
    shape_full=!melody_write(active_city,seq_layer,held_seq_variation,held_seq_step,note);
}
static void panel_seq_release(unsigned key)
{
    if(held_seq_step==16||key!=held_seq_key)return;
    held_recorded=false;
    if(page==PAGE_SEQ && seq_held_valid() && fm1_ms-held_seq_at<275u){
        if(seq_layer || !draft_matches(active_city,held_seq_slot))remember_held();
        if(seq_layer){
            edit_note(1,1);held_seq_step=16;panel_show();return;
        }
        unsigned bit=1u<<held_seq_step;
        if(draft_matches(active_city,held_seq_slot))draft.mask[held_seq_lane]^=bit;
        else if(held_seq_lane)panel_drum[active_city][held_seq_lane-1][held_seq_slot]^=bit;
        else panel_kick[active_city][held_seq_slot]^=bit;
    }
    held_seq_step=16;panel_show();
}
