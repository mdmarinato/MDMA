/* SPDX-License-Identifier: GPL-3.0-only */
/* The key groups follow the hardware from left to right. */
static void panel_key_map(uint16_t ink)
{
    const bool arp=page==PAGE_PERF,seq=page==PAGE_SEQ,drums=seq && !seq_layer;
    const bool held=seq && held_seq_step<16;
    panel_header(arp?"ARP":seq?"SEQ":page==PAGE_STAGE?"MAP":page==PAGE_MIX?"MIXER":"LIST",ink);
    panel_text(98,33,1,ink,ALIGN_CENTER,"CONTROLS");
    panel_text(8,54,1,PANEL_OFF,ALIGN_LEFT,"BLACK KEYS");
    for(unsigned i=0;i<11;i++){
        const int x=8+i*20;
        const uint16_t colour=i<4?scene_ink[i]:i==10?C_WHITE:layer_ink[layer_order[i-4]];
        const uint16_t face=prisma && (!arp || i<4)?colour:PANEL_HIT;
        char digit[4];
        panel_uint(digit,i+1);
        cv_rect(x,62,18,19,face);
        panel_text(x+9,74,1,C_BLACK,ALIGN_CENTER,digit);
    }
    cv_rect(8,84,78,2,ink);
    panel_text(47,98,1,C_WHITE,ALIGN_CENTER,arp?"ADD SCENE":"DRUM SCENES");
    if(arp){
        cv_rect(88,84,78,2,ink);
        cv_rect(168,84,38,2,ink);
        panel_text(127,98,1,C_WHITE,ALIGN_CENTER,"SAVE/LOAD AB");
        panel_text(187,98,1,C_WHITE,ALIGN_CENTER,"CHAIN");
    }else{
        cv_rect(88,84,118,2,ink);
        panel_text(147,98,1,C_WHITE,ALIGN_CENTER,drums?"DRUM MUTES":"LAYERS");
    }
    cv_rect(208,84,18,2,ink);
    panel_text(217,98,1,C_WHITE,ALIGN_CENTER,arp?"ARP":"ALL");

    static const char *const knobs[][4]={
        {"VOL","PAN","FLT","RES"},{"REV","DLY","PHS","SAT"},{"LO","L-MID","H-MID","HI"},
        {"ORDER","RATE","OCTAVES","GATE"},{"DRAFT","PREVIEW","APPLY","LAYER"},
        {"VEL","TIME","ATK","REL"},{"HIT %","EVERY","REPEAT","TONE"},{"FLT","RES","REV","DLY"},
        {"NOTE","MODE","OCTAVE","RESET"},{"-","-","-","LAYER"}};
    unsigned bank=arp?3:!seq?knob_bank:drums?(held?5+step_bank:4):held?8:9;
    for(int i=0;i<4;i++){
        const int x=8+56*i;
        const char key[]={'K',(char)('1'+i),0};
        cv_rect(x,110,53,34,PANEL_ROW);
        panel_text(x+26,122,1,ink,ALIGN_CENTER,key);
        panel_text(x+26,137,1,C_WHITE,ALIGN_CENTER,knobs[bank][i]);
    }
    const char *keys[]={seq?"WHITE":"PRESETS",seq?"ENV":"SELECT",
        page==PAGE_HOME?"HOLD REC":"REC",seq?"SEQ":"HOME"};
    const char *actions[]={seq?(seq_layer==4?"DRONE":"STEPS"):"CITY",seq?"BANK":"LAYER",
        seq?(held?"CLEAR":"UNDO"):page==PAGE_HOME?"SKIN":page==PAGE_STAGE?"SCOPE":"ENCODERS",
        seq?"EXIT":page==PAGE_HOME?"MAP":page==PAGE_STAGE?"MIXER":"LIST"};
    if(page==PAGE_STAGE){keys[3]="SEL";actions[3]=map_static?"SHOW MOTION":"STATIC VIEW";}
    if(arp){
        keys[0]="WHITE";actions[0]="PLAY";
        keys[1]="OCT +/-";actions[1]="LAYER";
        keys[2]="PRESETS";actions[2]="CITY";
        keys[3]="SELECT / SEL";actions[3]="MIDI TARGET / LEARN";
    }
    if(drums && !held){keys[3]="OCT +/-";actions[3]="LAYER";}
    if(seq && !drums){keys[1]=held?"SELECT":"OCT +/-";actions[1]="LAYER";}
    if(arp && perf_focus==PERF_CHAIN){
        keys[0]="9 / 10";actions[0]="CLEAR / RUN";
        keys[1]="LFO";actions[1]="UNDO";
    }else if(arp && (learn_armed || perf_focus==PERF_MIDI)){
        keys[0]="ENV";actions[0]="CLEAR CC";
        keys[1]="SELECT";actions[1]="MIDI TARGET";
        keys[2]="MIDI KNOB";actions[2]="ASSIGN CC";
        keys[3]="SEL";actions[3]=learn_armed?"CANCEL":"LEARN";
    }else if(arp && (perf_focus==PERF_FILL || fill_active || fill_queued)){
        keys[2]="ALGO";actions[2]="FILL LENGTH";
        keys[3]="REC";actions[3]="QUEUE / CANCEL";
    }else if(arp){
        keys[0]="ALGO / REC";actions[0]="FILL LENGTH / QUEUE";
    }
    for(unsigned i=0;i<4;i++){
        int y=151+i*21;
        if(!(i&1))cv_rect(8,y,224,20,PANEL_ROW);
        panel_text(14,y+13,1,ink,ALIGN_LEFT,keys[i]);
        panel_text(226,y+13,1,C_WHITE,ALIGN_RIGHT,actions[i]);
    }
}

typedef struct { const char *control, *action; } ControlHint;
static void panel_help(void)
{
    const uint16_t ink=layer_ink[page==PAGE_SEQ?seq_layer:selected_layer];
    const char *title="LIST";
    ControlHint rows[6];
    unsigned count=0;
#define TIP(key, action) do { \
    if(count<sizeof rows/sizeof rows[0])rows[count++]=(ControlHint){key,action}; \
} while(0)
    switch(page){
    case PAGE_PERF:
    case PAGE_SEQ:
    case PAGE_HOME:
    case PAGE_STAGE:
    case PAGE_FX:
        panel_key_map(ink);
        return;
    case PAGE_MIX:
        if(!mix_calibration){panel_key_map(ink);return;}
        title="ENCODERS";
        TIP("K1 - K4","MEASURE");
        TIP("CPU GUARD","REDUCED FX");
        TIP("REC","MIXER");
        break;
    case PAGE_EDIT:
        title="EDIT";
        TIP("SELECT","ROW");
        TIP("K1 - K4","VALUES");
        TIP("ALGO","MODE");
        TIP("OCT +/-","LAYER");
        TIP("REC","MOD ROUTES");
        TIP("EDIT","LIST");
        break;
    case PAGE_GLO:
        title="GLOBAL";
        TIP("SELECT","ROW");
        TIP("PRESETS","CITY");
        if(global_row==GLO_SYSTEM)TIP("OCT+","SYSTEM");
        else if(global_row!=GLO_CREATE && global_row!=GLO_DELETE)
            TIP("ALGO",global_row==GLO_RESET?"SCOPE":"VALUE");
        if(global_row>=GLO_CREATE && global_row<=GLO_RESET)TIP("OCT+","REVIEW");
        TIP("GLO","EXIT");
        break;
    case PAGE_SAVE:
        title="SAVE";
        TIP("SELECT","ROW");
        TIP("PRESETS","CITY");
        if(save_row==SAVE_MAIN)TIP("ALGO","SCOPE");
        if(save_row==SAVE_POINT && point_present[RETURN_POINT_KIND] && point_available[RETURN_POINT_KIND])
            TIP("ALGO","ACTION");
        TIP("OCT+","REVIEW");
        TIP("SAVE ALL","AUTO ON");
        TIP("SAVE","EXIT");
        break;
    case PAGE_SCL:
        title="SCALE";
        TIP("K1","ROOT");
        TIP("K2","MAJ / MIN");
        TIP("WHITE","ROOT");
        TIP("SEL","EXIT");
        break;
    case PAGE_LAB:
        title=lab_names[lab_tab];
        if(lab_tab==LAB_MATRIX){
            TIP("SELECT","SLOT");
            TIP("OCT +/-","LAYER");
            TIP("K1 / K2","FROM / TO");
            TIP("K3 / K4","AMT / HZ");
        }else if(lab_tab==LAB_ENV){
            TIP("OCT +/-","LAYER");
            TIP("K1 - K4","ADSR");
            TIP("SELECT","CURVE");
            TIP("ALGO","AMOUNT");
        }else if(lab_tab==LAB_TUNE){
            TIP("SELECT","NOTE");
            TIP("K1","CENTS");
        }else if(lab_tab==LAB_GROUPS){
            TIP("SELECT","SCENE");
            TIP("K1 +","STORE");
            TIP("K1 -","CLEAR");
            TIP("K2","RECALL");
        }else if(lab_tab==LAB_STUDIO){
            TIP("SELECT","CONTROL BANK");
            TIP("K1-K4","ADJUST");
            TIP("SEQ K1","DRAFT RHYTHM");
        }else if(lab_tab==LAB_LIVE){
            TIP("METERS","STRIP LEVELS");
            TIP("PEAK","MASTER LIMIT");
        }else if(lab_tab==LAB_SYSTEM){
            TIP("K1 +","RAM STEPS");
            TIP("K1 -","SAVED");
            TIP("K2 +","MGR7 PROJECT");
            TIP("GLO","BACK");
            break;
        }else{
            TIP("TRACE","WAVE");
            TIP("BARS","SPECTRUM");
            TIP("L / R","PEAKS");
        }
        TIP("REC","NEXT");
        TIP("HOLD REC","TOOLS");
        break;
    }
#undef TIP
    panel_header(title,ink);
    panel_text(98,33,1,ink,ALIGN_CENTER,"CONTROLS");
    for(unsigned i=0;i<count;i++){
        const int y=45+31*i;
        panel_row(y,28,false,ink);
        panel_text(13,y+20,2,ink,ALIGN_LEFT,rows[i].control);
        panel_text(227,y+20,2,C_WHITE,ALIGN_RIGHT,rows[i].action);
    }
}
