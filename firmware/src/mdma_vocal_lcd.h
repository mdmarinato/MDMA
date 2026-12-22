/* SPDX-License-Identifier: GPL-3.0-only */
static void vocal_keyboard(void)
{
    uint16_t ink=list_ink(LAYER_COUNT+POST_VOCAL);
    panel_header("VOCAL",ink);
    char text[22],count[10],symbol[2]={0};
    char *p=panel_uint(count,vocal_len);
    memcpy(p,"/40",4);
    panel_text(15,55,1,ink,ALIGN_LEFT,"TYPE A PHRASE");
    panel_text(224,55,1,PANEL_OFF,ALIGN_RIGHT,count);
    panel_row(64,42,false,ink);
    for(unsigned row=0;row<2;row++){
        unsigned n=0;
        while(n<20 && row*20+n<vocal_len){text[n]=vocal_draft[row*20+n];n++;}
        text[n]=0;
        panel_text(16,79+18*row,1,C_WHITE,ALIGN_LEFT,text);
    }
    if(vocal_pick<VOCAL_DONE)symbol[0]=vocal_letters[vocal_pick];
    const char *choice=vocal_pick==VOCAL_DONE?"DONE":vocal_pick==VOCAL_DELETE?"DELETE":
                       symbol[0]==' '?"SPACE":symbol;
    panel_row(116,39,true,ink);
    panel_text(120,141,2,C_WHITE,ALIGN_CENTER,choice);
    panel_text(120,173,1,ink,ALIGN_CENTER,"SELECT LETTER   OCT+ ADD");
    panel_text(120,193,1,PANEL_OFF,ALIGN_CENTER,"ENV DELETE    REC CLEAR TEXT");
    panel_hint(panel_event?panel_event:"SEL APPLY AND PLAY    OCT- CANCEL",PANEL_OFF);
}

static unsigned vocal_grid_at=16;

static void vocal_grid(int x,int y,uint16_t ink)
{
    const bool beat=vocal_mode==VOCAL_BEAT;
    vocal_grid_at=beat?panel_beat():16;
    for(unsigned i=0;i<16;i++){
        int left=x+i*14;
        cv_rect(left,y+5,10,14,beat && (vocal_steps>>i&1)?ink:PANEL_DIM);
        if(beat && i==vocal_step)cv_rect(left,y+21,10,2,C_WHITE);
        if(i==vocal_grid_at)cv_rect(left,y,10,3,ink);
    }
}

static void panel_vocal_sequence(void)
{
    const uint16_t ink=list_ink(LAYER_COUNT+POST_VOCAL);
    const bool beat=vocal_mode==VOCAL_BEAT;
    panel_header("VOCAL",ink);
    panel_row(43,23,true,ink);
    panel_text(15,57,1,C_WHITE,ALIGN_LEFT,"PATTERN");
    panel_text(224,57,1,ink,ALIGN_RIGHT,vocal_modes[vocal_mode]);
    char phrase[31];
    unsigned j=0;
    for(;j<sizeof phrase-1 && vocal_text[j];j++)phrase[j]=vocal_text[j];
    phrase[j]=0;
    panel_text(15,79,1,PANEL_OFF,ALIGN_LEFT,phrase);
    vocal_grid(10,88,ink);
    panel_text(15,125,1,PANEL_OFF,ALIGN_LEFT,beat?"BEAT PLAYS ONE WORD PER HIT":"CHOOSE BEAT TO EDIT STEPS");
    for(unsigned k=0;k<4;k++){
        const int y=135+19*k;
        char number[5];
        const bool step_pitch=beat && !k;
        const int value=step_pitch?vocal_step_pitch[vocal_step]:vocal_control[k];
        if(value<0)number[0]='-';
        panel_uint(number+(value<0),(unsigned)(value<0?-value:value));
        reader_focus(k,true);
        panel_row(y,18,false,ink);
        panel_text(15,y+12,1,C_WHITE,ALIGN_LEFT,step_pitch?"STEP PITCH":vocal_labels[k]);
        panel_text(224,y+12,1,ink,ALIGN_RIGHT,number);
        reader_focus(k,false);
    }
    panel_hint(beat?"OCT+ HIT   SEL ON / OFF   SEQ BACK":"ALGO MODE   SEL ON / OFF   SEQ BACK",PANEL_OFF);
}
