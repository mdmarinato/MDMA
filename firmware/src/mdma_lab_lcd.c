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
    panel_text(12,232,1,PANEL_OFF,ALIGN_LEFT,"STEP");
    lab_value(57,232,groove_enabled?(panel_drum_position&15u)+1:0,1,C_WHITE);
    panel_text(228,232,1,ink,ALIGN_RIGHT,audio_lite?"LOAD GUARD":"86 HZ - 11.6 KHZ");
}

static void lab_system(uint16_t ink)
{
    unsigned ram=0,pool=0,late=0,id=0;
#ifdef MDMA_TARGET
    extern uint32_t _data_start[],_bss_end[],_pool_start[],_pool_end[];
    ram=(uintptr_t)_bss_end-(uintptr_t)_data_start;
    pool=(uintptr_t)_pool_end-(uintptr_t)_pool_start;
    id=mdma_jedec;
    late=audio_timing.overruns;
    panel_text(228,55,1,PANEL_OFF,ALIGN_RIGHT,"V" APP_VER);
#endif
    panel_text(12,55,1,ink,ALIGN_LEFT,id==0x856014?"PUYA P25Q80":id==0xB36014?"UC25HQ80":"UNKNOWN FLASH");
    const char *labels[]={"AUDIO MAX US","LATE BLOCKS","RAM / 98304","POOL / 344064","LCD MAX US","MIDI GAP MAX MS","JITTER MAX MS","LONG INTERVALS"};
    unsigned values[]={mdma_audio_max_ticks/FM1_TICKS_PER_US,late,ram,pool,lcd_peak_us,clock_gap_max,clock_jitter_max,clock_gaps};
    for(unsigned i=0;i<8;i++){
        int y=70+14*i;
        panel_text(12,y,1,PANEL_OFF,ALIGN_LEFT,labels[i]);
        lab_value(228,y,values[i],1,C_WHITE);
    }
    panel_text(12,185,1,ink,ALIGN_LEFT,live_expand?"K1 16 SAVED + 48 RAM":"K1 16 SAVED");
    lab_value(228,185,extra_steps(),1,C_WHITE);
    panel_text(12,205,1,C_WHITE,ALIGN_LEFT,safe_boot?"SAFE MODE / WRITES OFF":
        groove_save_ready?"SAVE READY":"SAVE PROTECTED");
}
static void panel_lab(void)
{
    static const char *const names[]={"MATRIX","CONTOUR","TUNING","GROUPS","SCOPE","SYSTEM"};
    static const char *const sources[]={"OFF","SINE","TRI","ENV","VEL"};
    static const char *const targets[]={"VOL","PAN","FLT","RES","REV","DLY","PHS","SAT","PITCH"};
    const unsigned l=selected_layer;
    const uint16_t ink=layer_ink[l];
    panel_header(names[lab_tab],ink);
    if(lab_tab==LAB_SCOPE){lab_scope(ink);return;}
    if(lab_tab==LAB_SYSTEM)lab_system(ink);
    if(lab_tab==LAB_MATRIX){
        panel_text(12,56,1,C_WHITE,ALIGN_LEFT,layer_label[l]);
        panel_text(228,56,1,PANEL_OFF,ALIGN_RIGHT,"SELECT SLOT");
        panel_text(16,78,1,PANEL_OFF,ALIGN_LEFT,"SRC     DEST     DEPTH    HZ/10");
        for(unsigned i=0;i<4;i++){
            const ModRoute r=routes[l][i];
            int y=100+i*27;
            panel_row(y-14,22,i==lab_slot,ink);
            panel_text(16,y,1,ink,ALIGN_LEFT,sources[r.source]);
            panel_text(66,y,1,C_WHITE,ALIGN_LEFT,targets[r.target]);
            lab_value(150,y,r.depth,1,C_WHITE);
            lab_value(215,y,r.rate,1,C_WHITE);
        }
        panel_text(120,206,1,ink,ALIGN_CENTER,"K1 - K4   PRESETS LAYER");
    }
    if(lab_tab==LAB_ENV){
        ModContour c=contours[l];
        panel_text(12,55,1,ink,ALIGN_LEFT,layer_label[l]);
        panel_text(226,55,1,PANEL_OFF,ALIGN_RIGHT,"ROUTE ENV IN MATRIX");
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
            char tag[]="A";tag[0]="ADSR"[i];
            panel_text(12+i*56,164,1,ink,ALIGN_LEFT,tag);
            lab_value(54+i*56,164,i==2?c.s:lengths[i],1,C_WHITE);
        }
        panel_text(12,197,1,PANEL_OFF,ALIGN_LEFT,"SEL CURVE");
        lab_value(96,197,c.curve,1,C_WHITE);
        panel_text(124,197,1,PANEL_OFF,ALIGN_LEFT,"ALG AMOUNT");
        lab_value(226,197,c.amount,1,C_WHITE);
    }
    if(lab_tab==LAB_TUNE){
        for(unsigned i=0;i<12;i++){
            int x=10+(i%4)*56,y=52+i/4*42;
            cv_rect(x,y,51,37,i==lab_pitch?ink:PANEL_ROW);
            panel_text(x+6,y+13,1,i==lab_pitch?C_BLACK:ink,ALIGN_LEFT,note_names[i]);
            lab_value(x+43,y+29,cents[i],1,i==lab_pitch?C_BLACK:C_WHITE);
        }
        panel_text(120,200,1,ink,ALIGN_CENTER,"SELECT NOTE   K1 CENTS");
    }
    if(lab_tab==LAB_GROUPS){
        for(unsigned i=0;i<4;i++){
            unsigned mask=scene_mutes[i];
            int y=70+i*28;
            panel_row(y-16,23,lab_scene==i,ink);
            panel_text(14,y,1,C_WHITE,ALIGN_LEFT,scene_names[i]);
            if(!(mask&64u))panel_text(216,y,1,PANEL_OFF,ALIGN_RIGHT,"FREE");
            else for(unsigned k=0;k<6;k++)cv_rect(106+k*19,y-9,14,9,mask&(1u<<k)?PANEL_DIM:ink);
        }
        panel_text(120,188,1,ink,ALIGN_CENTER,"SELECT SCENE   K2 RECALL");
        panel_text(120,204,1,C_WHITE,ALIGN_CENTER,"K1 + STORE   - CLEAR");
    }
    panel_text(120,231,1,PANEL_OFF,ALIGN_CENTER,"REC NEXT   HOME EXIT   SESSION");
}
