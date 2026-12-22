/* SPDX-License-Identifier: GPL-3.0-only */
static void lab_value(int x,int y,int v,unsigned scale,uint16_t ink)
{
    char text[14];
    if(v<0)text[0]='-';
    panel_uint(text+(v<0),v<0?0u-(unsigned)v:(unsigned)v);
    panel_text(x,y,scale,ink,ALIGN_RIGHT,text);
}

static void lab_scope(uint16_t ink)
{
    static int16_t trace[216];
    static unsigned bars[12],peak[2];
    if(scope.count==SCOPE_N){
        unsigned at=scope_trigger();
        for(unsigned i=0;i<216;i++)trace[i]=scope.mono[at+i];
        for(unsigned b=0;b<12;b++)bars[b]=scope_band(b);
        for(unsigned i=0;i<2;i++)peak[i]=scope.peak[i];
        scope.count=0;
    }
    cv_rect(8,47,224,78,PANEL_ROW);
    for(int x=12;x<228;x+=36)cv_rect(x,50,1,72,PANEL_DIM);
    for(int y=50;y<=122;y+=18)cv_rect(12,y,216,1,PANEL_DIM);
    for(int i=1;i<216;i++)cv_line(11+i,86-trace[i-1]/930,12+i,86-trace[i]/930,ink);
    for(unsigned b=0;b<12;b++){
        int x=14+18*b;
        cv_rect(x,132,13,54,PANEL_ROW);
        if(bars[b])cv_rect(x,186-bars[b],13,bars[b],b<4?layer_ink[1]:b<8?ink:layer_ink[3]);
    }
    for(unsigned c=0;c<2;c++){
        int y=196+12*c;
        panel_text(10,y+6,1,C_WHITE,ALIGN_LEFT,c?"R":"L");
        cv_rect(22,y,206,6,PANEL_DIM);
        cv_rect(22,y,206*peak[c]/32768,6,peak[c]>=32767?layer_ink[0]:ink);
    }
    /* Strip levels are taps already published by the mixer. The trace,
     * spectrum and L/R meters stay on the combined bus. */
    const unsigned l=list_layer(scope_strip);
    const unsigned strip_peak=l<LAYER_COUNT?panel_pcm_peaks[l]:post_peak[l-LAYER_COUNT];
    const char *label=l<LAYER_COUNT?layer_label[l]:l==LAYER_COUNT+POST_VOCAL?"VOCAL":"SAMPLE";
    panel_text(10,223,1,list_ink(l),ALIGN_LEFT,label);
    cv_rect(73,217,155,6,PANEL_DIM);
    cv_rect(73,217,strip_peak>=32767?155:155*strip_peak/32768,6,list_ink(l));
    panel_text(12,232,1,PANEL_OFF,ALIGN_LEFT,"STEP");
    panel_text(71,232,1,PANEL_OFF,ALIGN_LEFT,"FULL MIX");
    lab_value(57,232,groove_enabled?(panel_drum_position&15u)+1:0,1,C_WHITE);
    panel_text(228,232,1,ink,ALIGN_RIGHT,tool_return==PAGE_MIX_TOOLS?"OCT- BACK":"86 HZ - 11.6 KHZ");
}

static void lab_system(uint16_t ink)
{
    unsigned ram=0,pool=0,id=0;
#ifdef MDMA_TARGET
    extern uint32_t _data_start[],_bss_end[],_pool_start[],_pool_end[];
    ram=(uintptr_t)_bss_end-(uintptr_t)_data_start;
    pool=(uintptr_t)_pool_end-(uintptr_t)_pool_start;
    id=mdma_jedec;
    panel_text(228,55,1,PANEL_OFF,ALIGN_RIGHT,"V" APP_VER);
#endif
    panel_text(12,55,1,ink,ALIGN_LEFT,id==0x856014?"PUYA P25Q80":id==0xB36014?"UC25HQ80":"UNKNOWN FLASH");
    const unsigned ticks=mdma_audio_max_ticks,late=late_blocks();
    if(system_details){
        const char *labels[]={"PEAK BLOCK US","LATE SINCE BOOT","RAM / 98304","POOL / 344064",
            "LCD MAX US","MIDI GAP MAX MS","JITTER MAX MS","LONG INTERVALS","SAVE FORMAT"};
        unsigned values[]={ticks/FM1_TICKS_PER_US,late,ram,pool,lcd_peak_us,clock_gap_max,clock_jitter_max,clock_gaps};
        for(unsigned i=0;i<9;i++){
            int y=72+17*i;
            panel_text(12,y,1,PANEL_OFF,ALIGN_LEFT,labels[i]);
            if(i<8)lab_value(228,y,values[i],1,i==1 && late?ALERT:C_WHITE);
            else panel_text(228,y,1,C_WHITE,ALIGN_RIGHT,project_mode?"MGR7":"MGR6");
        }
        panel_hint("TURN SELECT FOR AUDIO TEST",PANEL_OFF);
        return;
    }
    const unsigned free=audio_headroom(ticks),missed=late-test_late_base;
    uint16_t status=missed || free<10?ALERT:free<20?scene_ink[1]:SUCCESS;
    panel_row(63,79,false,ink);
    panel_text(14,83,1,C_WHITE,ALIGN_LEFT,"AUDIO HEADROOM");
    char amount[12];
    char *end=panel_uint(amount,free);
    *end++='%';*end=0;
    panel_text(226,83,2,status,ALIGN_RIGHT,ticks?amount:"--");
    cv_rect(14,91,212,5,PANEL_DIM);
    if(ticks && free)cv_rect(14,91,free*212/100,5,status);
    panel_text(14,112,1,PANEL_OFF,ALIGN_LEFT,"LATE BLOCKS");
    lab_value(226,112,missed,1,missed?ALERT:C_WHITE);
    panel_text(14,130,1,PANEL_OFF,ALIGN_LEFT,"AUDIO");
    panel_text(226,130,1,C_WHITE,ALIGN_RIGHT,quality_status());
    panel_text(12,158,1,ink,ALIGN_LEFT,"SAVE MODE");
    panel_text(228,158,1,C_WHITE,ALIGN_RIGHT,project_mode?"PROJECT":"CITIES");
    const char *steps=project_mode?"64 EDITS + STUDIO":live_expand?"16 SAVED + 48 TEMPORARY":"16 SAVED EDITS";
    panel_text(12,175,1,PANEL_OFF,ALIGN_LEFT,steps);
    unsigned available=0;
    for(unsigned i=0;i<edit_capacity();i++)available+=!step_shapes[i].key;
    char slots[12];
    memcpy(panel_uint(slots,available)," FREE",6);
    panel_text(228,175,1,C_WHITE,ALIGN_RIGHT,slots);
    const char *state=safe_boot?"SAFE MODE / WRITES OFF":!groove_save_ready?"SAVE PROTECTED":
        project_full?"PROJECT TOO LARGE":autosave_suspended?"AUTOSAVE PAUSED / SAVE ALL":
        project_mode?"STUDIO SETTINGS INCLUDED":"KNOB 1 EXTRA STEPS   KNOB 2 PROJECT";
    panel_text(120,199,1,project_full || !groove_save_ready?ALERT:C_WHITE,ALIGN_CENTER,state);
    panel_hint("SEL RESET METERS   SELECT DETAILS",PANEL_OFF);
}
static const char *const lab_names[]={"ROUTES","ENVELOPE","TUNING","MUTES","SCOPE","STUDIO","LEVELS","SYSTEM"};
static void panel_tool_menu(void)
{
    const uint16_t ink=layer_ink[selected_layer];
    panel_header("TOOLS",ink);
    for(unsigned i=0;i<LAB_COUNT;i++){
        static const char *const hint[]={
            "LINK A SOURCE TO A TARGET","SET THE FOUR ENVELOPE STAGES",
            "OFFSET EACH NOTE IN CENTS","SAVE DRUM MUTES BY SCENE","VIEW WAVE AND SPECTRUM",
            "GROOVE AND SOUND","SCENE AND LEVELS"};
        int y=40+28*i;
        bool chosen=tool_choice==i;
        panel_row(y,26,chosen,ink);
        char n[]={(char)('1'+i),0};
        if(chosen && panel_skin!=SKIN_CLASSIC)soft_rect(12,y+4,20,18,ink);
        panel_text(22,y+16,1,chosen?(panel_skin!=SKIN_CLASSIC?C_BLACK:ink):PANEL_OFF,ALIGN_CENTER,n);
        panel_text(45,y+11,1,chosen?ink:C_WHITE,ALIGN_LEFT,lab_names[i]);
        panel_text(45,y+23,1,PANEL_OFF,ALIGN_LEFT,hint[i]);
        if(i==lab_tab)cv_rect(214,y+11,6,6,ink);
    }
}

static void studio_draw(uint16_t ink)
{
    static const char *const labels[STUDIO_COUNT]={
        "DUCK AMOUNT","ATTACK","RELEASE","CURVE",
        "SOURCE","TARGET","VELOCITY","TRANSIENT",
        "INTRO","GROOVE","TENSION","PEAK",
        "TIMING","VELOCITY","SEED","MORPH BARS",
        "XY PATH","CYCLES / 8 BEATS","SIZE","ROOM SEND",
        "HIGH PASS","MONO BASS","AIR","TRIM",
        "HAT","OPEN","CLAP","PERCUSSION",
        "LANE","PULSES","LENGTH","ROTATE",
        "ACCENT","CHANCE","BASS FILTER","ROOM TYPE",
        "DRUM BODY","BASS BITE","PLUCK","LEAD",
        "AMBIENCE WIDTH","SPARKS","SYNC BEATS","LIMIT MILLISECONDS",
        "X TARGET","Y TARGET","SMOOTH","DITHER",
        "LEAD CYCLE","DENSITY","ACCENT","PLUCK REPLY",
        "BASS CYCLE","GLIDE","BASS BODY","LEAD TRIANGLE"};
    static const char *const groups[]={"DUCK","DYNAMICS","ENERGY","HUMANIZE","MAP",
        "MASTER","SWING","EUCLIDEAN","RHYTHM / FX","COLOR","SPACE","OUTPUT","PHRASE","BASS / SYNTH"};
    _Static_assert(sizeof groups/sizeof *groups==STUDIO_COUNT/4,"missing Studio page");
    panel_text(12,58,2,ink,ALIGN_LEFT,groups[studio_page]);
    lab_value(227,58,studio_page+1,2,C_WHITE);
    for(unsigned k=0;k<4;k++){
        unsigned p=studio_page*4+k;
        int y=66+33*k;
        panel_row(y,30,false,ink);
        char number[]="KNOB 1"; number[5]+=(char)k;
        panel_text(15,y+18,1,ink,ALIGN_LEFT,number);
        panel_text(58,y+18,1,C_WHITE,ALIGN_LEFT,labels[p]);
        if((p>=XY_PATH && p<=XY_SIZE) || p==XY_X || p==XY_Y){
            char digits[12];
            panel_text(221,y+18,1,ink,ALIGN_RIGHT,motion_value(p,digits));
        }else if(p==PHRASE_MODE || p==BASS_CYCLE){
            static const char *const cycles[]={"OFF","4 BARS","2 BARS","1 BAR","CITY 4","CITY 8","CITY 16"};
            panel_text(221,y+18,1,ink,ALIGN_RIGHT,cycles[studio[p]]);
        }else if(p==PHRASE_DENSITY && !studio[p])
            panel_text(221,y+18,1,ink,ALIGN_RIGHT,"AUTO");
        else lab_value(221,y+20,studio[p],2,ink);
    }
    if((studio_page==PHRASE_MODE/4 || studio_page==BASS_CYCLE/4) && studio[studio_page*4]>=4)
        panel_hint(project_mode?"SAVED CITY CYCLES NEED MDMA 0.8.5":"CITY CYCLE RESETS ON POWER OFF",PANEL_OFF);
    else if(studio_page!=ENERGY_INTRO/4)panel_hint("SELECT BANK  KNOBS 1-4 EDIT  SEL BACK",PANEL_OFF);
    else{
        panel_text(120,213,1,ink,ALIGN_CENTER,"EXTRA HATS AND PERCUSSION");
        panel_text(120,229,1,PANEL_OFF,ALIGN_CENTER,"ALL LAYERS  FILTER / REVERB / DRIVE");
    }
}
/* The sequencer advances its counter as soon as it schedules step 16. */
static unsigned audible_bar(unsigned bar,unsigned position)
{
    return (bar-(bar && (position&15)==15))%1000+1;
}
static void live_draw(uint16_t ink)
{
    const unsigned position=panel_drum_position;
    const bool running=groove_enabled && position!=~0u;
    const unsigned scene=running?(position>>4)&3:groove_edits[active_city].scene;
    panel_text(12,64,2,ink,ALIGN_LEFT,scene_names[scene]);
    if(running){
        panel_text(141,64,1,PANEL_OFF,ALIGN_LEFT,"BAR");
        lab_value(227,64,audible_bar(groove_bar,position),2,C_WHITE);
    }else panel_text(227,64,1,PANEL_OFF,ALIGN_RIGHT,"STOPPED");
    bool full_scale=false;
    for(unsigned i=0;i<LIST_COUNT;i++){
        const unsigned l=list_layer(i);
        const bool post=l>=LAYER_COUNT;
        const unsigned peak=post?post_peak[l-LAYER_COUNT]:panel_pcm_peaks[l];
        if(peak>=32767)full_scale=true;
        const int y=75+15*i;
        const char *label=!post?layer_label[l]:l==LAYER_COUNT+POST_VOCAL?"VOCAL":"SAMPLE";
        panel_text(12,y+9,1,C_WHITE,ALIGN_LEFT,label);
        cv_rect(73,y,153,8,PANEL_ROW);
        cv_rect(73,y,peak>=32767?153:(int)(peak*153/32768),8,peak>=32767?layer_ink[0]:list_ink(l));
    }
    for(unsigned i=0;i<16;i++)
        cv_rect(10+14*i,199,11,8,running && (position&15)==i?ink:PANEL_DIM);
    if(peak_hold)panel_hint("MASTER LIMITER ACTIVE",layer_ink[0]);
    else if(full_scale)panel_hint("LAYER AT FULL SCALE",layer_ink[0]);
    else panel_hint(tool_return==PAGE_MIX_TOOLS?"OCT- BACK TO MIX MENU":"RECORD FOR NEXT TOOL",PANEL_OFF);
}

static void panel_lab(void)
{
    const unsigned l=selected_layer;
    bool session=(lab_tab==LAB_ENV || lab_tab==LAB_MATRIX) && editor_post;
    const uint16_t ink=lab_tab==LAB_STUDIO?display_palette->accent:layer_ink[session?LAYER_COUNT+editor_post-1:l];
    if(tool_menu){panel_tool_menu();return;}
    panel_header(lab_names[lab_tab],ink);
    if(lab_uses_layer() && lab_tab!=LAB_SCOPE)panel_context(session?(editor_post==POST_SAMPLE+1?"SAMPLE":"VOCAL"):layer_label[l],ink);
    if(lab_tab==LAB_STUDIO){panel_context("GLOBAL",PANEL_OFF);studio_draw(ink);return;}
    if(lab_tab==LAB_LIVE){live_draw(ink);return;}
    if(lab_tab==LAB_SCOPE){lab_scope(ink);return;}
    if(lab_tab==LAB_SYSTEM){lab_system(ink);return;}
    if(lab_tab==LAB_MATRIX && session){
        static const char *const slots[]={"LFO A","LFO B","LFO C","LFO D"};
        static const char *const labels[]={"SHAPE","PHASE","DEPTH","RATE"};
        panel_text(12,56,1,ink,ALIGN_LEFT,slots[lab_slot]);
        panel_text(226,56,1,C_WHITE,ALIGN_RIGHT,"AMPLITUDE");
        for(unsigned k=0;k<4;k++){
            int y=66+36*k;
            panel_row(y,32,true,ink);
            panel_text(15,y+20,1,C_WHITE,ALIGN_LEFT,labels[k]);
            lab_value(218,y+20,session_mod[editor_post-1][session_lfo_index(k)],1,C_WHITE);
        }
        panel_hint("SELECT SLOT   OCT- OCT+ LAYER",PANEL_OFF);
        return;
    }
    if(lab_tab==LAB_MATRIX){
        panel_hint("SELECT SLOT   OCT- OCT+ LAYER",PANEL_OFF);
        panel_text(14,58,1,PANEL_OFF,ALIGN_LEFT,"FROM");
        panel_text(75,58,1,PANEL_OFF,ALIGN_LEFT,"TO");
        panel_text(171,58,1,PANEL_OFF,ALIGN_RIGHT,"DEPTH");
        panel_text(225,58,1,PANEL_OFF,ALIGN_RIGHT,"HZ");
        for(unsigned i=0;i<4;i++){
            const ModRoute r=routes[l][i];
            const int y=66+i*37;
            const uint16_t fg=r.source?C_WHITE:PANEL_OFF;
            panel_row(y,33,i==lab_slot,ink);
            panel_text(14,y+22,2,r.source?ink:PANEL_OFF,ALIGN_LEFT,mod_sources[r.source]);
            panel_text(75,y+20,1,fg,ALIGN_LEFT,mod_targets[r.target]);
            lab_value(171,y+22,r.depth,2,fg);
            char hz[8];
            char *end=panel_uint(hz,r.rate/10);
            *end++='.';
            *end++='0'+r.rate%10;
            *end=0;
            panel_text(225,y+20,1,fg,ALIGN_RIGHT,hz);
        }
    }
    if(lab_tab==LAB_ENV){
        ModContour c=contours[l];
        if(session){
            const volatile uint8_t *p=session_mod[editor_post-1];
            c=(ModContour){p[0],p[1],p[2],p[3],64,127};
        }
        cv_rect(8,50,224,96,PANEL_ROW);
        int x=12,y=140;
        const int levels[]={127,c.s,c.s,0};
        const unsigned lengths[]={c.a,c.d,60,c.r};
        for(unsigned i=0;i<4;i++){
            int end=x+6+lengths[i]*190u/(60u+c.a+c.d+c.r);
            int start=i?levels[i-1]:0,prev=x;
            for(int j=1;j<=16;j++){
                int nx=x+(end-x)*j/16;
                int val=start+(levels[i]-start)*j/16;
                int ny=140-mod_curve(val,c.curve)*c.amount*70/(127*127);
                cv_line(prev,y,nx,ny,ink);
                y=ny;prev=nx;
            }
            x=end;cv_rect(x-1,y-1,3,3,C_WHITE);
            static const char *const tags[]={"ATTACK","DECAY","SUSTAIN","RELEASE"};
            panel_text(12+i*56,160,1,ink,ALIGN_LEFT,tags[i]);
            lab_value(38+i*56,176,i==2?c.s:lengths[i],1,C_WHITE);
        }
        if(session){
            panel_text(120,197,1,PANEL_OFF,ALIGN_CENTER,"AMPLITUDE");
            panel_hint("OCT- OCT+ LAYER    ENV BACK",ink);
            return;
        }
        panel_hint(panel_event?panel_event:envelope_slot(l)==4?
            "SEL LINK TO FILTER":"SEL VIEW ROUTE    ENV BACK",ink);
        panel_text(12,197,1,PANEL_OFF,ALIGN_LEFT,"CURVE");
        lab_value(96,197,c.curve,1,C_WHITE);
        panel_text(124,197,1,PANEL_OFF,ALIGN_LEFT,"AMOUNT");
        lab_value(226,197,c.amount,1,C_WHITE);
    }
    if(lab_tab==LAB_TUNE){
        for(unsigned i=0;i<12;i++){
            int x=10+(i%4)*56,y=48+i/4*50;
            cv_rect(x,y,51,45,i==lab_pitch?ink:PANEL_ROW);
            panel_text(x+6,y+13,1,i==lab_pitch?C_BLACK:ink,ALIGN_LEFT,note_names[i]);
            lab_value(x+43,y+36,cents[i],2,i==lab_pitch?C_BLACK:C_WHITE);
        }
        panel_hint("GLOBAL TUNING   KNOB 1 CENTS",PANEL_OFF);
    }
    if(lab_tab==LAB_GROUPS){
        for(unsigned i=0;i<4;i++){
            unsigned mask=scene_mutes[i];
            int y=85+i*36;
            panel_row(y-21,32,lab_scene==i,ink);
            panel_text(14,y,2,C_WHITE,ALIGN_LEFT,scene_names[i]);
            if(!(mask&64u))panel_text(216,y,1,PANEL_OFF,ALIGN_RIGHT,"EMPTY");
            else for(unsigned k=0;k<6;k++)cv_rect(106+k*19,y-9,14,9,mask&(1u<<k)?PANEL_DIM:ink);
        }
        panel_hint(panel_event?panel_event:"DRUMS    KNOB 1 STORE    KNOB 2 LOAD",PANEL_OFF);
        for(unsigned k=0;k<6;k++){
            char name[3]={drum_names[k][0],drum_names[k][1],0};
            panel_text(113+19*k,54,1,ink,ALIGN_CENTER,name);
        }
    }

}
