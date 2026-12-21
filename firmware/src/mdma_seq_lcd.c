/* SPDX-License-Identifier: GPL-3.0-only */
static void panel_variation_pixels(int x, int y, unsigned variation, uint16_t colour)
{
    for (unsigned i = 0; i < 8; ++i)
        cv_rect(x + 6 * i, y, 4, 4, i == variation ? colour : PANEL_DIM);
}

/* Reconstruct from the sparse edits once per grid draw, never on a live
 * cursor tick. Undo, city changes and restored data cannot leave stale marks. */
typedef struct {
    int8_t velocity[6][16];
    uint16_t probability[6],repeat[6],locks;
} DrumMarks;

static void drum_marks(DrumMarks *m,unsigned city,unsigned slot)
{
    memset(m,0,sizeof *m);
    const unsigned shape=step_key(city,slot,0,0);
    const unsigned rule=rule_key(city,slot,0,0);
    const unsigned lock=lock_key(city,slot,0);
    for(unsigned i=0;i<edit_capacity();i++){
        const StepShape *p=&step_shapes[i];
        const unsigned a=p->key-shape,b=p->key-rule,c=p->key-lock;
        if(a<96)m->velocity[a/16][a%16]=p->value[0];
        if(b<96){
            if(p->value[0]<0)m->probability[b/16]|=1u<<(b%16);
            if(p->value[1] || p->value[2])m->repeat[b/16]|=1u<<(b%16);
        }
        if(c<16)m->locks|=1u<<c;
    }
}

static void panel_seq(void)
{
    const GrooveEdit *edit = &groove_edits[active_city];
    const unsigned variation = layer_variation[active_city][seq_layer];
    const unsigned origin = layer_origin[active_city][seq_layer];
    const uint16_t colour = layer_ink[seq_layer];
    panel_header("SEQ",colour);
    panel_context(scene_names[edit->scene],layer_ink[0]);
    panel_variation_pixels(8, 56, variation, colour);
    char context[18] = "> V1";
    context[3] = (char)('1' + variation);
    memcpy(context + 4, " / ", 3);
    memcpy(context + 7, layer_label[seq_layer], panel_text_length(layer_label[seq_layer]) + 1);
    panel_text(62, 60, 1, C_WHITE, ALIGN_LEFT, context);
    if(seq_layer==4){
        panel_text(120,133,2,colour,ALIGN_CENTER,"DRONE");
        panel_hint(panel_event?panel_event:"HOLD WHITE KEYS TO PLAY",colour);
        return;
    }
    const char *transfer=seq_held && !seq_fired && held_seq_step==16?
        seq_layer?"OCT- COPY     OCT+ PASTE":"OCT- COPY   OCT+ PASTE   SEL MUTES":0;
    if(seq_layer){
        for(unsigned i=0;i<16;i++){
            int x=8+56*(i%4), y=69+36*(i/4);
            int note=melody_value(active_city,seq_layer,variation,i);
            bool held=held_seq_step==i;
            if(held || held_seq_step>=16){
                if(note>0)reader_number(note);
                else reader_word(note==STEP_TIE?"Tie":note==STEP_REST?"Rest":"Auto");
            }
            char digits[6],index[6];
            *panel_uint(digits,note>0?note:0)=0;
            *panel_uint(index,i+1)=0;
            cv_rect(x,y,53,33,held?colour:PANEL_ROW);
            panel_text(x+4,y+10,1,held?C_BLACK:PANEL_OFF,ALIGN_LEFT,index);
            if(note==STEP_AUTO && !held)
                cv_rect(x+19,y+17,15,2,PANEL_OFF);
            else panel_text(x+26,y+25,note>0?2:1,held?C_BLACK:colour,ALIGN_CENTER,
                            note>0?digits:note==STEP_TIE?"TIE":note==STEP_REST?"REST":"AUTO");
            if(visible_playhead==i)cv_rect(x,y+31,53,2,C_WHITE);
        }
        panel_hint(transfer?transfer:shape_full?"STEP MEMORY FULL":panel_event?panel_event:
                   "TAP STEP    HOLD TO EDIT NOTE",colour);
        return;
    }

    if(preview_kit())panel_text(232,60,1,C_WHITE,ALIGN_RIGHT,
        draft.bars==PREVIEW_WAIT?"NEXT BAR":draft.bars==2?"PREVIEW 1/2":"PREVIEW 2/2");
    else panel_fill_banner(232, 60, ALIGN_RIGHT);
    const unsigned slot = edit->scene + 4u * variation;
    DrumMarks marks;
    drum_marks(&marks,active_city,slot);
    if(!shape_full)for(unsigned step=0;step<16;step++){
        int x=49+1115*step/100;
        if(marks.locks&(1u<<step))cv_rect(x+2,69,5,5,scene_ink[1]);
        else if(!(step%4))cv_rect(x,71,8,2,PANEL_OFF);
    }
    const GroovePattern *groove = &groove_patterns[city_pattern_bank(origin)][edit->scene][variation];
    for (unsigned lane = 0; lane < 6; ++lane) {
        const uint16_t mask = groove->hit[lane] ^ (draft_matches(active_city,slot)?draft.mask[lane]:drum_edit_mask(active_city,lane,slot));
        const int y = 78 + 23 * lane;
        panel_row(y, 21, lane == drum_lane, colour);
        const bool muted=drum_muted(lane);
        if(lane==drum_lane){
            reader_word(drum_names[lane]);
            if(muted)reader_word("Muted");
            if(held_seq_step<16)reader_word(mask&(1u<<held_seq_step)?"Hit":"Rest");
            else if(!mask)reader_word("Empty");
            else{
                reader_word("Hits");
                for(unsigned k=0;k<16;k++)if(mask&(1u<<k))reader_number(k+1);
            }
        }
        uint16_t lane_ink=panel_skin!=SKIN_CLASSIC?layer_ink[layer_order[lane]]:PANEL_HIT;
        if(muted){
            cv_line(9,y+8,13,y+12,C_WHITE);cv_line(9,y+12,13,y+8,C_WHITE);
        }
        panel_text(17,y+13,1,muted?PANEL_OFF:lane==drum_lane?colour:lane_ink,ALIGN_LEFT,drum_names[lane]);
        for(unsigned step=0;step<16;++step){
            int x=49+1115*step/100;
            bool hit=mask&(1u<<step);
            const int velocity=marks.velocity[lane][step];
            const int h=velocity<0?10+velocity*6/10:10+velocity*2/10;
            if(step && !(step%4))cv_rect(x-2,y+3,1,15,PANEL_OFF);
            if(hit && muted)panel_box(x,y+4,8,10,PANEL_OFF);
            else if(panel_skin!=SKIN_CLASSIC){
                if(hit)soft_rect(x,y+14-h,8,h,lane_ink);
                else soft_rect(x,y+4,8,10,step%4?PANEL_DIM:RGB(87,94,97));
            }else{
                cv_rect(x,y+4,8,10,hit?PANEL_HIT:step%4?PANEL_DIM:RGB(80,80,80));
                if(velocity)cv_rect(x,y+2,1+(velocity+10)*7/20,1,C_WHITE);
            }
            if(marks.probability[lane]&(1u<<step))
                for(int j=0;j<8;j+=2)cv_rect(x+j,y+10,1,3,hit?PANEL_BG:C_WHITE);
            if(marks.repeat[lane]&(1u<<step))cv_rect(x+1,y+18,6,1,lane_ink);
        }
        if (visible_playhead < 16u)
            cv_rect(49 + 1115 * visible_playhead / 100, y + 15, 8, 2, colour);
    }
    if(held_seq_step<16 && draft_matches(active_city,slot)){
        panel_hint("APPLY RHYTHM BEFORE STEP EDITS",colour);
    }else if(held_seq_step<16){
        static const char *const names[][4]={{"VELOCITY","TIMING","ATTACK","RELEASE"},{"CHANCE %","INTERVAL","REPEAT","TONE"},{"FILTER","RESONANCE","REVERB","DELAY"}};
        unsigned s=held_seq_slot,l=held_seq_lane,t=held_seq_step;
        unsigned key=step_bank==1?rule_key(active_city,s,l,t):step_bank?lock_key(active_city,s,t):step_key(active_city,s,l,t);
        int idx=shape_index(key);
        for(unsigned k=0;k<4;++k){
            int x=35+56*(int)k,y=220;
            panel_text(x,y,1,colour,ALIGN_CENTER,names[step_bank][k]);
            int n=idx<0?0:step_shapes[idx].value[k];
            if(!step_bank)n=50+5*n;
            else if(step_bank==1)n+=k==0?100:k<3?1:0;
            char v[8];v[0]='-';*panel_uint(v+(n<0),n<0?-n:n)=0;
            panel_text(x,y+13,1,C_WHITE,ALIGN_CENTER,v);
        }
        if(shape_full)panel_text(120,72,1,C_WHITE,ALIGN_CENTER,"STEP MEMORY FULL");
    }else{
        const char *state=transfer?transfer:shape_full?"STEP MEMORY FULL":panel_event?panel_event:
            drum_solo?"DRUM SOLO":0;
        if(state)panel_hint(state,colour);
        else if(panel_skin!=SKIN_CLASSIC){
            static const char *const actions[]={"GENERATE","LISTEN","APPLY","LAYER"};
            const bool pending=draft_matches(active_city,slot);
            for(unsigned i=0;i<4;i++){
                int x=8+56*i;
                soft_rect(x,215,54,11,PANEL_ROW);
                panel_text(x+27,223,1,pending && (i==1 || i==2)?C_WHITE:colour,ALIGN_CENTER,actions[i]);
            }
            panel_text(120,236,1,pending?colour:PANEL_OFF,ALIGN_CENTER,pending?
                (draft.preview?"LISTENING   KNOB 2 OR 3 LEFT CANCEL":"NEW RHYTHM   KNOB 2 OR 3 LEFT CANCEL"):
                (drum_mutes==63?"ALL DRUMS MUTED":"HOLD STEP TO EDIT"));
        }
        else if(draft_matches(active_city,slot)){
            panel_text(120,221,1,colour,ALIGN_CENTER,draft.preview?"LISTENING TO NEW RHYTHM":"NEW RHYTHM   KNOB 2 RIGHT LISTEN");
            panel_text(120,234,1,C_WHITE,ALIGN_CENTER,"KNOB 3 APPLY   2 OR 3 LEFT CANCEL");
        }else{
            panel_text(120,221,1,colour,ALIGN_CENTER,"KNOBS   1 GENERATE  2 LISTEN  3 APPLY");
            panel_text(120,234,1,PANEL_OFF,ALIGN_CENTER,drum_mutes==63?"ALL DRUMS MUTED   KNOB 4 LAYER":"KNOB 4 LAYER    HOLD STEP TO EDIT");
        }
    }
}
