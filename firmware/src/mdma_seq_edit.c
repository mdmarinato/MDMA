/* SPDX-License-Identifier: GPL-3.0-only */
static unsigned seq_current_slot(void){return groove_edits[active_city].scene+4u*layer_variation[active_city][0];}
static void panel_draft(unsigned knob,int direction)
{
    const unsigned slot=seq_current_slot();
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
    }else if(draft_matches(active_city,slot)){
        if(direction<0)draft.ready=draft.preview=false;
        else if(knob==1)draft.preview=true;
        else if(knob==2){
            remember(UNDO_STEP,0,slot);
            for(unsigned l=0;l<6;++l){
                volatile uint16_t *mask=l?&panel_drum[active_city][l-1][slot]:&panel_kick[active_city][slot];
                *mask=draft.mask[l];
            }
            draft.ready=draft.preview=false;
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
        remember_held();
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
