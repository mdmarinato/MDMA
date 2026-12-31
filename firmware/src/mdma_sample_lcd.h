/* SPDX-License-Identifier: GPL-3.0-only */
static void panel_sample_wave(uint16_t ink)
{
    enum { COLS=72, X=13, CENTER=94, HALF=13 };
    unsigned start=(unsigned)creative_get(CREATIVE_START)*(COLS-2)/127u;
    unsigned end=start+2u+(COLS-start-2u)*creative_get(CREATIVE_LENGTH)/127u;
    if(creative_bar()){start=0;end=COLS;}
    if(!creative_ready()){
        panel_text(X,100,1,PANEL_OFF,ALIGN_LEFT,creative_bar_waiting()?"WAITING FOR BAR":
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
        cv_rect(X+2*start,109,2*(end-start)-1,2,ink);
    }
    panel_text(224,83,1,PANEL_OFF,ALIGN_RIGHT,"TONE");
    /* Relative gain of the existing one-pole TONE filter. The table is
     * 2*(1-cos(w)) in Q8, sampled at increasing audible frequencies. */
    static const uint16_t bin[]={0,1,3,6,11,22,44,88,176,341,618,1024};
    const unsigned a=creative_get(CREATIVE_TONE)+1;
    for(unsigned i=0;i<sizeof bin/sizeof *bin;i++){
        unsigned den=a*a+((128-a)*bin[i]>>1);
        unsigned gain=a*a*15/den;
        cv_rect(178+i*4,109-gain,2,1,ink);
    }
}

static void sample_value(unsigned row,const char *label,unsigned v,unsigned limit,bool pitch,uint16_t ink)
{
    int y=116+23*(int)row;
    char value[12];
    if(pitch){
        value[0]=v<12?'-':'+';
        panel_uint(value+1,v<12?12-v:v-12);
    }else if(!limit)memcpy(value,v?"ON\0":"OFF",4);
    else panel_uint(value,v);
    reader_focus(row,true);
    panel_row(y,20,false,ink);
    panel_text(14,y+13,1,C_WHITE,ALIGN_LEFT,label);
    panel_text(225,y+13,1,ink,ALIGN_RIGHT,value);
    if(limit)cv_rect(15,y+17,208*v/limit,2,ink);
    reader_focus(row,false);
}

static void sample_eq_value(unsigned row,const char *label,int gain,uint16_t ink)
{
    int y=116+23*(int)row;
    char value[6];
    char *digits=value;
    if(gain)*digits++=gain<0?'-':'+';
    panel_uint(digits,gain<0?-gain:gain);
    reader_focus(row,true);
    panel_row(y,20,false,ink);
    panel_text(14,y+13,1,C_WHITE,ALIGN_LEFT,label);
    panel_text(225,y+13,1,ink,ALIGN_RIGHT,value);
    reader_focus(row,false);
    const int middle=119,width=gain<0?-104*gain/EQ_FLAT:104*gain/(15-EQ_FLAT);
    cv_rect(15,y+17,208,2,PANEL_DIM);
    cv_rect(middle-(gain<0?width:0),y+17,width,2,ink);
    cv_rect(middle,y+16,1,4,PANEL_OFF);
}

static void panel_sample(uint16_t ink)
{
    const bool ready=creative_ready(),bar=creative_bar(),recording=creative_state()==CREATIVE_CAPTURE;
    const bool capture=sample_bank==SAMPLE_CAPTURE || !ready;
    const bool steps=!capture && sample_bank==SAMPLE_STEPS;
    const bool trim=!capture && !steps && (sample_bank==SAMPLE_TRIM || bar);
    const bool chaos=!capture && sample_bank==SAMPLE_CHAOS && !bar;
    const char *hint=0;
    panel_header(capture?"CAPTURE":"SAMPLE",ink);
    if(capture){
        const char *const labels[]={"K1 CHOP","K2 LOOP"};
        const char *const details[]={sample_chop_choices[sample_chop_fx],sample_loop_choices[sample_loop_tone]};
        for(unsigned i=0;i<2;i++){
            int y=43+32*i;
            panel_row(y,29,i==sample_capture_loop,ink);
            reader_focus(i,true);
            if(i==sample_capture_loop)reader_word(i?"Selected LOOP":"Selected CHOP");
            panel_text(15,y+12,1,C_WHITE,ALIGN_LEFT,labels[i]);
            panel_text(224,y+12,1,ink,ALIGN_RIGHT,details[i]);
            panel_text(15,y+24,1,PANEL_OFF,ALIGN_LEFT,i?"1 BAR 4/4":"0.37 SEC");
            reader_focus(i,false);
        }
        const unsigned input=creative_input(),deck=creative_deck();
        reader_focus(2,true);
        panel_row(108,27,false,ink);
        panel_text(15,124,1,C_WHITE,ALIGN_LEFT,recording?"K3 LOCKED":"K3 INPUT");
#ifdef MDMA_NATIVE_UI_LAB
        const char *radio_input=mdma_native_ui_running()?"NATIVE RADIO":"RADIO / UDP";
#else
        const char *radio_input="RADIO / UDP";
#endif
        panel_text(224,124,1,ink,ALIGN_RIGHT,input==1?"BLUETOOTH":input==2?"USB":radio_input);
        reader_focus(2,false);
        reader_focus(3,true);
        panel_row(140,30,false,ink);
        panel_text(15,156,1,C_WHITE,ALIGN_LEFT,"K4 BT FADE");
        char balance[20]="LOCAL ";
        if(deck){
            char *end=panel_uint(balance+6,101-deck);
            memcpy(end,"  BT ",5);
            panel_uint(end+5,deck-1);
            cv_rect(15,163,208,2,PANEL_DIM);
            cv_rect(15+204*(deck-1)/100,161,4,6,ink);
        }
        panel_text(224,156,1,ink,ALIGN_RIGHT,deck?balance:"OFF");
        reader_focus(3,false);
        panel_text(15,192,1,PANEL_OFF,ALIGN_LEFT,
            creative_bar_waiting()?"WAITING FOR DOWNBEAT":recording?"RECORDING":
            creative_source_lost()?"CAPTURE LOST SOURCE":creative_clock_stopped()?"CANCELED: CLOCK STOPPED":ready?(bar?"LOOP READY":"CHOP READY"):"READY TO ARM");
        hint=clear_armed?"REC AGAIN TO REPLACE":creative_bar_waiting()?"OCT- CANCEL":recording?"OCT- DISCARD RECORDING":
            ready?"REC RECORD   EDIT CLIP":"REC RECORD";
    }else{
        if(!steps)panel_text(15,76,1,PANEL_OFF,ALIGN_LEFT,sample_capture_loop?"NEXT TAKE: LOOP":"NEXT TAKE: CHOP");
        panel_row(43,23,true,ink);
        panel_text(15,57,1,C_WHITE,ALIGN_LEFT,steps?"PATTERN":bar?"LOOP":trim?"CHOP":chaos?"LORENZ":"SOUND");
        panel_text(224,57,1,ink,ALIGN_RIGHT,steps?sample_modes[sample_pattern.mode]:
            trim?(creative_playing(creative_state())?"ON":"OFF"):sample_sound_mode()==CREATIVE_LOOP?"NORMAL":sample_names[sample_sound_mode()]);
        if(trim)panel_sample_wave(ink);
        if(bar && !steps){
            sample_value(0,"K1 LEVEL",creative_get(CREATIVE_MIX),127,false,ink);
            sample_value(1,"K2 TONE",creative_get(CREATIVE_TONE),127,false,ink);
            sample_eq_value(2,"K3 LOW EQ",post_controls[POST_SAMPLE].eq[0]-EQ_FLAT,ink);
            sample_eq_value(3,"K4 HIGH EQ",post_controls[POST_SAMPLE].eq[3]-EQ_FLAT,ink);
        }else if(steps){
            const unsigned mode=sample_pattern.mode;
            const bool user=mode==SAMPLE_USER;
            if(user){
                const unsigned mask=sample_mask();
                for(unsigned i=0;i<16;i++){
                    int x=10+i*14;
                    cv_rect(x,90,10,12,mask&(1u<<i)?ink:PANEL_DIM);
                    if(i==sample_step)cv_rect(x,105,10,3,C_WHITE);
                    if(i==sample_pattern.playhead)cv_rect(x,85,10,3,ink);
                }
                char label[12]="STEP ";
                panel_uint(label+5,sample_step+1);
                panel_text(15,82,1,PANEL_OFF,ALIGN_LEFT,label);
                sample_value(0,"K1 HIT",(mask>>sample_step)&1u,0,false,ink);
                if(!bar){
                    sample_value(1,"K2 SLICE",sample_pattern.slice[sample_step]+1,16,false,ink);
                    sample_value(2,"K3 PITCH",sample_pattern.pitch[sample_step],24,true,ink);
                }else panel_text(15,153,1,PANEL_OFF,ALIGN_LEFT,"GATE ONLY / LOOP KEEPS PHASE");
                sample_value(3,"K4 LEVEL",sample_pattern.level[sample_step],127,false,ink);
            }else{
                panel_text(15,130,1,PANEL_OFF,ALIGN_LEFT,mode==SAMPLE_DERIVE?"DRUM PATTERN GATE":"NO STEP GATE");
                if(mode==SAMPLE_DERIVE)sample_value(3,"K4 VARIATION",sample_pattern.variation+1,8,false,ink);
            }
        }else{
            static const char *const labels[12]={
                "K1 LEVEL","K2 POSITION","K3 GRAIN SIZE","K4 TONE",
                "K1 START","K2 LENGTH","K3 REVERSE","K4 PITCH",
                "K1 SPEED","K2 POSITION","K3 PITCH DEPTH","K4 STEREO"};
            unsigned bank=trim?SAMPLE_TRIM:chaos?SAMPLE_CHAOS:SAMPLE_SOUND;
            for(unsigned k=0;k<4;k++){
                if(bank==SAMPLE_SOUND && sample_sound_mode()==CREATIVE_LOOP && (k==1 || k==2))continue;
                unsigned j=4*bank+k;
                sample_value(k,labels[j],creative_get(j),j==CREATIVE_REVERSE?0:creative_limit(j),
                    j==CREATIVE_PITCH,ink);
            }
        }
        hint=clear_armed?"OCT+ CLEAR   OCT- CANCEL":steps?(sample_pattern.mode==SAMPLE_USER?
            "SELECT STEP   ALGO MODE":"ALGO MODE   SEQ BACK"):bar?"SEL PLAY   REC CAPTURE":
            trim?"EDIT SOUND   SEL PLAY":chaos?"EDIT CHOP   SEL PLAY":"SELECT PLAYBACK   EDIT CHOP";
    }
    panel_hint(panel_event?panel_event:hint,PANEL_OFF);
}
