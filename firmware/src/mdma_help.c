/* SPDX-License-Identifier: GPL-3.0-only */
/* Show only controls that apply to the current page. */
static void panel_help(void)
{
    const uint16_t ink=layer_ink[page==PAGE_SEQ?seq_layer:selected_layer];
    const char *title="LIVE";
    const char *rows[9]={0};
    unsigned count=0;
#define TIP(line) rows[count++]=(line)
    switch(page){
    case PAGE_PERF:
        title="ARP";
        TIP("PRESETS     CHOOSE SOUND");
        TIP("WHITE KEYS  HOLD A CHORD");
        TIP("BLACK 11    ARP ON / OFF");
        TIP("1-4         ADD SCENE");
        TIP("9 / 10      CLEAR / RUN CHAIN");
        TIP("5/6  7/8    STORE / LOAD MIX A/B");
        TIP("LFO         UNDO CHAIN EDIT");
        TIP("ALG / REC   FILL LENGTH / QUEUE");
        TIP("SELECT CC   SEL LEARN   ENV CLEAR");
        break;
    case PAGE_SEQ:
        title=layer_label[seq_layer];
        TIP("K4          CHOOSE LAYER");
        TIP("ALGORITHM   VARIATION");
        if(!seq_layer){
            TIP("SELECT      DRUM LANE");
            TIP("WHITE KEY   TAP OR HOLD A STEP");
            TIP("BLACK 5-10  MUTE   11 ALL ON");
            TIP("LFO + 5-10  SOLO");
            TIP("ENV         SHAPE / RULES / LOCKS");
            TIP("K1 DRAFT    K2 HEAR   K3 APPLY");
        }else if(seq_layer==4){
            TIP("WHITE KEYS  PLAY DRONE");
            TIP("TAP EDIT    SHAPE THE SOUND");
        }else{
            TIP("WHITE KEY   HOLD A STEP");
            TIP("K1 / K3     NOTE / OCTAVE");
            TIP("K2          AUTO / NOTE / REST / TIE");
            TIP("K4          RESET HELD STEP");
        }
        TIP("REC         UNDO   SEQ EXIT");
        break;
    case PAGE_EDIT:
        title="EDIT";
        TIP("SELECT      HIGHLIGHT PARAMETER");
        TIP("K1 - K4     ADJUST MATCHING ROW");
        TIP("ALGORITHM   CHANGE ROW MODE");
        TIP("OCT +/-     CHANGE LAYER");
        TIP("REC         OPEN MATRIX");
        TIP("TAP EDIT    BACK TO LIST");
        break;
    case PAGE_GLO:{
        static const char *const hints[]={
            "CHOOSE AUTO OR MANUAL TEMPO","SET SWING FROM 0 TO 40%",
            "CHOOSE HOLD OR ALIEN BASS","CHOOSE HOLD OR ALIEN LEAD",
            "ADD A CITY IN A FREE SLOT","REMOVE THE SELECTED CUSTOM CITY",
            "RESET ONE OR RESTORE FACTORY SET","CHOOSE INTERNAL, USB OR TRS"};
        title="GLOBAL";
        TIP(hints[global_row]);
        TIP("SELECT      CHOOSE ROW");
        TIP("PRESETS     CHOOSE CITY");
        if(global_row!=GLO_CREATE && global_row!=GLO_DELETE)
            TIP("ALGORITHM   CHANGE VALUE");
        if(global_row>=GLO_CREATE && global_row<=GLO_RESET)
            TIP("OCT+        REVIEW FIRST");
        TIP("GLO         EXIT");
        break;
    }
    case PAGE_SAVE:
        title="SAVE";
        TIP(save_row==SAVE_MAIN?"SAVE ONE CITY OR THE WHOLE SET":
            save_row==SAVE_POINT?"KEEP A SEPARATE CITY COPY":"REMOVE ONLY THE RETURN POINT");
        TIP("SELECT      CHOOSE ROW");
        TIP("PRESETS     CHOOSE CITY");
        if(save_row==SAVE_MAIN)TIP("ALGORITHM   ONE CITY / ALL");
        if(save_row==SAVE_POINT && point_present[RETURN_POINT_KIND] && point_available[RETURN_POINT_KIND])
            TIP("ALGORITHM   SAVE / LOAD");
        TIP("OCT+        REVIEW FIRST");
        TIP("SAVE        EXIT");
        break;
    case PAGE_SCL:
        title="SCALE";
        TIP("K1          ROOT NOTE");
        TIP("K2          MAJOR / MINOR");
        TIP("WHITE 1-12  SET ROOT");
        TIP("SEL         EXIT");
        break;
    case PAGE_LAB:{
        static const char *const lab_tips[][3]={
            {"SELECT      ROUTE SLOT","K1 SOURCE   K2 TARGET","K3 DEPTH    K4 SPEED"},
            {"K1 ATTACK   K2 DECAY","K3 SUSTAIN  K4 RELEASE","SELECT CURVE   ALG AMOUNT"},
            {"SELECT      NOTE","K1          TUNE IN CENTS",0},
            {"SELECT      SCENE","K1 + STORE  K1 - CLEAR","K2          RECALL DRUM MUTES"},
            {"TOP         WAVEFORM","BARS        FREQUENCIES","L / R       STEREO PEAKS"},
            {"K1 +        EXTRA RAM STEPS","K1 -        SAVED STEPS ONLY","RAM STEPS ARE TEMPORARY"}};
        title="TOOLS";
        if(lab_tab<=LAB_ENV)TIP("PRESETS     CHOOSE LAYER");
        for(unsigned i=0;i<3 && lab_tips[lab_tab][i];++i)TIP(lab_tips[lab_tab][i]);
        TIP("REC         NEXT TOOL");
        TIP("HOME        EXIT");
        break;
    }
    default:
        TIP("SELECT      CHOOSE LAYER");
        TIP("PRESETS     CHOOSE CITY");
        TIP("ALGORITHM   VARIATION");
        TIP("BLACK 1-4   SCENES");
        TIP("BLACK 5-10  LAYERS   11 ALL");
        TIP("FX          MIX / FX / EQ");
        TIP("LFO / ENV   SOLO / MUTE");
        TIP(page==PAGE_MIX?"REC         METER CHECK":page==PAGE_STAGE?"REC         SCOPE":"REC         SWITCH SKIN");
        TIP("HOME        LIST / MAP / MIXER");
    }
#undef TIP
    panel_header(title,ink);
    for(unsigned i=0;i<count;i++){
        int y=43+19*i;
        if(!(i&1))cv_rect(8,y,224,18,PANEL_ROW);
        panel_text(12,y+12,1,i?C_WHITE:ink,ALIGN_LEFT,rows[i]);
    }
    panel_text(120,231,1,ink,ALIGN_CENTER,"RELEASE EDIT TO RETURN");
}
