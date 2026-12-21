/* SPDX-License-Identifier: GPL-3.0-only */
static void panel_sample(uint16_t ink)
{
    static const char *const pages[]={"SOUND","TRIM","LORENZ","PATTERN"};
    static const char *const labels[]={
        "MIX","GRAIN POSITION","GRAIN SIZE","TONE",
        "START","LENGTH","REVERSE","PITCH",
        "ORBIT SPEED","POSITION DEPTH","PITCH DEPTH","STEREO DEPTH",
        "MODE","STEP SLICE","STEP PITCH","STEP LEVEL"};
    bool steps=sample_bank==SAMPLE_STEPS;
    bool user=sample_pattern.mode==SAMPLE_USER;
    panel_header("SAMPLE",ink);
    panel_row(43,25,true,ink);
    panel_text(15,58,1,C_WHITE,ALIGN_LEFT,pages[sample_bank]);
    if(steps){
        char step[10]="STEP ";
        panel_uint(step+5,sample_step+1);
        panel_text(224,58,1,user?ink:PANEL_OFF,ALIGN_RIGHT,user?step:"READ ONLY");
        for(unsigned i=0;i<16;i++){
            int x=10+i*14;
            bool hit=sample_pattern.mode && (sample_mask()>>i&1);
            cv_rect(x,75,10,12,hit?(user?ink:PANEL_OFF):PANEL_DIM);
            if(user && i==sample_step)cv_rect(x,89,10,3,C_WHITE);
            if(sample_pattern.mode && i==sample_pattern.playhead)cv_rect(x,70,10,3,user?ink:PANEL_OFF);
        }
    }else{
        panel_text(223,58,1,ink,ALIGN_RIGHT,sample_names[sample_actions[sample_choice]]);
        panel_text(15,86,1,PANEL_OFF,ALIGN_LEFT,creative_ready()?"CLIP READY":"RADIO / UDP");
        panel_text(223,86,1,ink,ALIGN_RIGHT,sample_names[creative_state()]);
    }
    for(unsigned k=0;k<4;k++){
        int y=97+28*k;
        unsigned i=sample_bank*4+k;
        const char *label=labels[i],*text=0;
        char number[12];
        unsigned v=creative_get(i),limit=creative_limit(i);
        if(steps){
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
        bool locked=steps && k && !user && !(k==3 && sample_pattern.mode==SAMPLE_DERIVE);
        panel_text(14,y+13,1,locked?PANEL_OFF:C_WHITE,ALIGN_LEFT,label);
        panel_text(225,y+13,1,locked?PANEL_OFF:ink,ALIGN_RIGHT,text);
        reader_focus(k,false);
    }
    panel_hint(clear_armed?"OCT+ CONFIRM   OCT- CANCEL":panel_event?panel_event:
        steps?(user?"ALGO MODE    OCT+ HIT    SEQ SOUND":"ALGO MODE    SEQ SOUND"):"ALGO MODE    EDIT PAGE    OCT+ APPLY",PANEL_OFF);
}
