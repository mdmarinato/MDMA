/* SPDX-License-Identifier: GPL-3.0-only */
/* The key groups follow the hardware from left to right. */
static void panel_key_map(uint16_t ink)
{
    const bool arp=page==PAGE_PERF,seq=page==PAGE_SEQ,drums=seq && !seq_layer;
    const bool held=seq && held_seq_step<16;
    panel_header(arp?"ARP":seq?"SEQ":page==PAGE_STAGE?"MAP":page==PAGE_MIX?"MIXER":"LIST",ink);
    panel_context(arp?"ARPEGGIATOR":seq?"SEQUENCER":"CONTROLS",ink);
    panel_text(8,54,1,PANEL_OFF,ALIGN_LEFT,"BLACK KEYS");
    if(!arp && !seq && !safe_boot && !motion_menu)
        panel_text(232,54,1,display_palette->accent,ALIGN_RIGHT,"EDIT + KNOBS FOR LIVE MIX");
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
        panel_text(127,98,1,C_WHITE,ALIGN_CENTER,"MIX A / B");
        panel_text(187,98,1,C_WHITE,ALIGN_CENTER,"CHAIN");
    }else{
        cv_rect(88,84,118,2,ink);
        panel_text(147,98,1,C_WHITE,ALIGN_CENTER,drums?"DRUM MUTES":"LAYERS");
    }
    cv_rect(208,84,18,2,ink);
    panel_text(217,98,1,C_WHITE,ALIGN_CENTER,arp?"ON":"ALL");

    static const char *const knobs[][4]={
        {"VOLUME","PAN","FILTER","RESONANCE"},{"REVERB","DELAY","PHASER","DRIVE"},
        {"LOW","LOW MID","HIGH MID","HIGH"},{"ORDER","RATE","OCTAVES","GATE"},
        {"DRAFT","PREVIEW","APPLY","LAYER"},{"VELOCITY","TIMING","ATTACK","RELEASE"},
        {"CHANCE","INTERVAL","REPEAT","TONE"},{"FILTER","RESONANCE","REVERB","DELAY"},
        {"NOTE","MODE","OCTAVE","RESET"},{"","","","LAYER"}};
    unsigned bank=arp?3:!seq?knob_bank:drums?(held?5+step_bank:4):held?8:9;
    for(int i=0;i<4;i++){
        const int x=8+113*(i%2),y=106+21*(i/2);
        const char key[]={'K','N','O','B',' ',(char)('1'+i),0};
        if(prisma)soft_rect(x,y,110,19,PANEL_ROW);
        else cv_rect(x,y,110,19,PANEL_ROW);
        if(!knobs[bank][i][0])continue;
        panel_text(x+5,y+12,1,ink,ALIGN_LEFT,key);
        panel_text(x+105,y+12,1,C_WHITE,ALIGN_RIGHT,knobs[bank][i]);
    }
    const char *keys[]={seq?"WHITE KEYS":"PRESETS",seq?"ENVELOPE":"SELECT KNOB",
        page==PAGE_HOME?"HOLD RECORD":"RECORD",seq?"SEQUENCER":"HOME"};
    const char *actions[]={seq?(seq_layer==4?"PLAY DRONE":"EDIT STEPS"):"CHANGE CITY",
        seq?"NEXT STEP BANK":"CHOOSE LAYER",seq?(held?"CLEAR STEP EDIT":"UNDO LAST EDIT"):
        page==PAGE_HOME?"SWITCH SKIN":page==PAGE_STAGE?"OPEN SCOPE":"CHECK ENCODERS",
        seq?"EXIT":page==PAGE_HOME?"OPEN MAP":page==PAGE_STAGE?"OPEN MIXER":"OPEN LIST"};
    if(page==PAGE_STAGE){
        keys[0]="SELECT BUTTON";actions[0]=map_static?"SHOW MOTION":"STATIC VIEW";
        keys[2]="TAP RECORD";
        keys[3]="HOLD RECORD";actions[3]="EDIT MOTION";
    }
    if(arp){
        keys[0]="WHITE KEYS";actions[0]="PLAY NOTES";
        keys[1]="OCTAVE +/-";actions[1]="CHOOSE LAYER";
        keys[2]="PRESETS";actions[2]="CHANGE CITY";
        keys[3]="SEL BUTTON";actions[3]="LEARN MIDI KNOB";
    }
    if(drums && !held){keys[3]="OCTAVE +/-";actions[3]="CHOOSE LAYER";}
    if(seq && !drums){keys[1]=held?"SELECT KNOB":"OCTAVE +/-";actions[1]="CHOOSE LAYER";}
    if(seq && !held && seq_layer!=4){
        keys[2]="RECORD / SELECT";actions[2]="UNDO / REDO";
        keys[3]="SEQ + OCT - / +";actions[3]="COPY / PASTE";
    }
    if(arp && perf_focus==PERF_CHAIN){
        keys[0]="KEYS 9 / 10";actions[0]="CLEAR / PLAY CHAIN";
        keys[1]="LFO";actions[1]="UNDO CHAIN";
    }else if(arp && (learn_armed || perf_focus==PERF_MIDI)){
        keys[0]="ENVELOPE";actions[0]="CLEAR ASSIGNMENT";
        keys[1]="SELECT KNOB";actions[1]="CHOOSE TARGET";
        keys[2]="CONTROLLER";actions[2]="TURN TO ASSIGN";
        keys[3]="SELECT BUTTON";actions[3]=learn_armed?"CANCEL":"START LEARNING";
    }else if(arp && (perf_focus==PERF_FILL || fill_active || fill_queued)){
        keys[2]="ALGORITHM";actions[2]="SET FILL LENGTH";
        keys[3]="RECORD";actions[3]="QUEUE OR CANCEL FILL";
    }else if(arp){
        keys[3]="ALGORITHM / REC";actions[3]="SET / QUEUE FILL";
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
        TIP("KNOBS 1 TO 4","COUNT CLICKS");
        TIP("AUDIO MAX","PEAK BLOCK TIME");
        TIP("RECORD","RETURN TO MIXER");
        break;
    case PAGE_EDIT:
        title="EDIT";
        TIP("SELECT KNOB","CHOOSE PARAMETER");
        TIP("KNOBS 1 TO 4","CHANGE VALUES");
        TIP("ALGORITHM","SWITCH MODE");
        TIP("OCTAVE +/-","CHANGE LAYER");
        TIP("RECORD","MODULATION ROUTES");
        TIP("EDIT","RETURN TO LIST");
        break;
    case PAGE_GLO:
        title="GLOBAL";
        TIP("SELECT KNOB","SCROLL THROUGH ROWS");
        TIP("PRESETS","CHANGE CITY");
        if(global_row==GLO_SYSTEM)TIP("OCTAVE +","OPEN SYSTEM");
        else if(global_row!=GLO_CREATE && global_row!=GLO_DELETE)
            TIP("ALGORITHM",global_row==GLO_RESET?"CHOOSE RESET SCOPE":"CHANGE VALUE");
        if(global_row>=GLO_CREATE && global_row<=GLO_RESET)TIP("OCTAVE +","REVIEW CHANGE");
        TIP("GLOBAL","RETURN TO LIST");
        break;
    case PAGE_SAVE:
        title="SAVE";
        TIP("SELECT KNOB","CHOOSE ROW");
        TIP("PRESETS","CHANGE CITY");
        if(save_row==SAVE_MAIN)TIP("ALGORITHM","ONE OR ALL CITIES");
        if(save_row==SAVE_POINT && point_present[RETURN_POINT_KIND] && point_available[RETURN_POINT_KIND])
            TIP("ALGORITHM","CHOOSE ACTION");
        TIP("OCTAVE +","REVIEW ACTION");
        TIP("SAVE ALL","RESUME AUTOSAVE");
        TIP("SAVE","RETURN TO LIST");
        break;
    case PAGE_SCL:
        title="SCALE";
        TIP("KNOB 1","SET ROOT NOTE");
        TIP("KNOB 2","MAJOR OR MINOR");
        TIP("WHITE KEYS","SET ROOT NOTE");
        TIP("SELECT BUTTON","RETURN TO LIST");
        break;
    case PAGE_LAB:
        title=lab_names[lab_tab];
        if(lab_tab==LAB_MATRIX){
            TIP("SELECT KNOB","CHOOSE SLOT");
            TIP("OCTAVE +/-","CHANGE LAYER");
            TIP("KNOBS 1 / 2","SOURCE / TARGET");
            TIP("KNOBS 3 / 4","DEPTH / RATE");
        }else if(lab_tab==LAB_ENV){
            TIP("OCTAVE +/-","CHANGE LAYER");
            TIP("KNOBS 1 TO 4","SHAPE ENVELOPE");
            TIP("SELECT KNOB","CHANGE CURVE");
            TIP("ALGORITHM","CHANGE AMOUNT");
        }else if(lab_tab==LAB_TUNE){
            TIP("SELECT KNOB","CHOOSE NOTE");
            TIP("KNOB 1","TUNE IN CENTS");
        }else if(lab_tab==LAB_GROUPS){
            TIP("SELECT KNOB","CHOOSE SCENE");
            TIP("KNOB 1 RIGHT","STORE MUTES");
            TIP("KNOB 1 LEFT","CLEAR GROUP");
            TIP("KNOB 2","RECALL MUTES");
        }else if(lab_tab==LAB_STUDIO){
            TIP("SELECT KNOB","CHANGE BANK");
            TIP("KNOBS 1 TO 4","CHANGE VALUES");
            TIP("SEQUENCER KNOB 1","DRAFT RHYTHM");
        }else if(lab_tab==LAB_LIVE){
            TIP("METERS","LAYER LEVELS");
            TIP("PEAK","MASTER LIMITER");
        }else if(lab_tab==LAB_SYSTEM){
            TIP("SELECT KNOB",system_details?"AUDIO TEST":"DEVICE DETAILS");
            TIP("SEL BUTTON","RESET AUDIO METERS");
            if(!system_details && !project_mode && !safe_boot){
                TIP("KNOB 1 RIGHT","TEMPORARY STEPS");
                TIP("KNOB 1 LEFT","SAVED STEPS ONLY");
                TIP("KNOB 2 RIGHT","ENABLE PROJECT");
            }else{
                TIP("HEADROOM","FREE AUDIO TIME");
                TIP("LATE BLOCKS","MISSED DEADLINES");
            }
            TIP("GLOBAL","GO BACK");
            break;
        }else{
            TIP("TRACE","WAVEFORM");
            TIP("BARS","FREQUENCY SPECTRUM");
            TIP("LEFT / RIGHT","PEAK LEVELS");
        }
        TIP("RECORD","NEXT TOOL");
        TIP("HOLD RECORD","CHOOSE TOOL");
        break;
    }
#undef TIP
    panel_header(title,ink);
    panel_context("CONTROLS",ink);
    for(unsigned i=0;i<count;i++){
        const int y=45+31*i;
        panel_row(y,28,false,ink);
        panel_text(15,y+17,1,ink,ALIGN_LEFT,rows[i].control);
        panel_text(225,y+17,1,C_WHITE,ALIGN_RIGHT,rows[i].action);
    }
}
