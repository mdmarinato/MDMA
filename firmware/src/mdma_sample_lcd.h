/* SPDX-License-Identifier: GPL-3.0-only */
static void panel_sample_wave(uint16_t ink)
{
    enum { COLS=72, X=13, CENTER=79, HALF=13 };
    unsigned start=(unsigned)creative_get(CREATIVE_START)*(COLS-2)/127u;
    unsigned end=start+2u+(COLS-start-2u)*creative_get(CREATIVE_LENGTH)/127u;
    if(creative_bar()){start=0;end=COLS;}
    if(!creative_ready()){
        panel_text(X,85,1,PANEL_OFF,ALIGN_LEFT,creative_bar_waiting()?"WAITING FOR BAR":
            creative_state()==CREATIVE_CAPTURE?"RECORDING":"NO CLIP");
    }else{
        static uint8_t top[COLS],height[COLS];
        static unsigned revision;
        const unsigned current=creative_wave_revision();
        if(revision!=current){
            for(unsigned i=0;i<COLS;i++){
                int low,high;
                creative_wave(i,COLS,&low,&high);
                top[i]=CENTER-(high*HALF/32768);
                height[i]=CENTER-(low*HALF/32768)-top[i]+1;
            }
            revision=current;
        }
        for(unsigned i=0;i<COLS;i++)
            cv_rect(X+2*i,top[i],1,height[i],i>=start && i<end?ink:PANEL_OFF);
        cv_rect(X+2*start,93,2*(end-start)-1,2,ink);
    }
    panel_text(224,72,1,PANEL_OFF,ALIGN_RIGHT,"TONE");
    /* Relative gain of the existing one-pole TONE filter. The table is
     * 2*(1-cos(w)) in Q8, sampled at increasing audible frequencies. */
    static const uint16_t bin[]={0,1,3,6,11,22,44,88,176,341,618,1024};
    const unsigned a=creative_get(CREATIVE_TONE)+1;
    for(unsigned i=0;i<sizeof bin/sizeof *bin;i++){
        unsigned den=a*a+((128-a)*bin[i]>>1);
        unsigned gain=a*a*15/den;
        cv_rect(178+i*4,93-gain,2,1,ink);
    }
}

static void panel_sample(uint16_t ink)
{
    static const char *const pages[]={"SOUND","CHOP","LORENZ","PATTERN"};
    static const char *const labels[]={
        "MIX","GRAIN POSITION","GRAIN SIZE","TONE",
        "START","LENGTH","REVERSE","PITCH",
        "ORBIT SPEED","POSITION DEPTH","PITCH DEPTH","STEREO DEPTH",
        "MODE","STEP SLICE","STEP PITCH","STEP LEVEL"};
    bool steps=sample_bank==SAMPLE_STEPS;
    bool bar=creative_bar();
    bool user=sample_pattern.mode==SAMPLE_USER && !bar;
    panel_header("SAMPLE",ink);
    panel_row(43,25,true,ink);
    panel_text(15,58,1,C_WHITE,ALIGN_LEFT,bar && sample_bank==SAMPLE_TRIM?"LOOP":pages[sample_bank]);
    if(steps){
        char step[10]="STEP ";
        panel_uint(step+5,sample_step+1);
        panel_text(224,58,1,user?ink:PANEL_OFF,ALIGN_RIGHT,user?step:bar?"CHOP ONLY":"READ ONLY");
        for(unsigned i=0;i<16;i++){
            int x=10+i*14;
            bool hit=!bar && sample_pattern.mode && (sample_mask()>>i&1);
            cv_rect(x,75,10,12,hit?(user?ink:PANEL_OFF):PANEL_DIM);
            if(user && i==sample_step)cv_rect(x,89,10,3,C_WHITE);
            if(!bar && sample_pattern.mode && i==sample_pattern.playhead)cv_rect(x,70,10,3,user?ink:PANEL_OFF);
        }
    }else{
        unsigned action=sample_actions[sample_choice];
        panel_text(223,58,1,ink,ALIGN_RIGHT,action==CREATIVE_CAPTURE?
            (sample_capture_loop?"REC LOOP":"REC CHOP"):sample_names[action]);
        if(sample_bank==SAMPLE_TRIM)panel_sample_wave(ink);
        else{
            panel_text(15,86,1,PANEL_OFF,ALIGN_LEFT,creative_bar_waiting()?"WAITING FOR BAR":
                creative_ready()?(bar?"LOOP 4/4":"CHOP READY"):"RADIO / UDP");
            panel_text(223,86,1,ink,ALIGN_RIGHT,sample_names[creative_state()]);
        }
    }
    for(unsigned k=0;k<4;k++){
        int y=97+28*k;
        unsigned i=sample_bank*4+k;
        const char *label=labels[i],*text=0;
        char number[12];
        unsigned v=creative_get(i),limit=creative_limit(i);
        if(bar && (steps || sample_bank==SAMPLE_TRIM))text="--";
        else if(steps){
            if(!k)text=sample_modes[sample_pattern.mode];
            else if(!user){
                if(k==3 && sample_pattern.mode==SAMPLE_DERIVE){
                    label="VARIATION";v=sample_pattern.variation+1;limit=8;
                }else text="--";
            }else if(k==1){v=sample_pattern.slice[sample_step]+1;limit=16;}
            else if(k==2){v=sample_pattern.pitch[sample_step];limit=24;}
            else{v=sample_pattern.level[sample_step];limit=127;}
        }else if(i==CREATIVE_REVERSE)text=v?"ON":"OFF";
        if(!text){
            if(i==CREATIVE_PITCH || (steps && k==2)){
                number[0]=v<12?'-':'+';
                panel_uint(number+1,v<12?12-v:v-12);
            }else panel_uint(number,v);
            text=number;
            cv_rect(15,y+23,208*v/limit,2,ink);
        }
        reader_focus(k,true);
        panel_row(y,22,false,ink);
        bool locked=(bar && (steps || sample_bank==SAMPLE_TRIM)) ||
            (steps && k && !user && !(k==3 && sample_pattern.mode==SAMPLE_DERIVE));
        panel_text(14,y+13,1,locked?PANEL_OFF:C_WHITE,ALIGN_LEFT,label);
        panel_text(225,y+13,1,locked?PANEL_OFF:ink,ALIGN_RIGHT,text);
        reader_focus(k,false);
    }
    panel_hint(clear_armed?"OCT+ CONFIRM   OCT- CANCEL":panel_event?panel_event:
        steps?(user?"ALGO MODE    OCT+ HIT    SEQ SOUND":"ALGO MODE    SEQ SOUND"):"ENV CHOP / LOOP    REC CAPTURE",PANEL_OFF);
}
