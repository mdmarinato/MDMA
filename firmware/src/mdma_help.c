/* SPDX-License-Identifier: GPL-3.0-only */
/* Help is a read-only overlay. The verbs below follow the same button
 * meanings as the panel, including the selected bank and pending rhythm. */
typedef struct { const char *control, *action; } ControlHint;
static void panel_help(void)
{
    const uint16_t ink=layer_ink[page==PAGE_SEQ?seq_layer:selected_layer];
    const char *title="LIST",*footer="RELEASE GLO TO RETURN";
    ControlHint rows[9];
    unsigned count=0;
#define TIP(key, action) do { \
    if(count<sizeof rows/sizeof rows[0])rows[count++]=(ControlHint){key,action}; \
} while(0)
    switch(page){
    case PAGE_PERF:
        title="ARP";
        TIP("WHITE KEYS",arp_on?"HOLD A CHORD":"PLAY NOTES");
        TIP("SEL / LAST BLACK",arp_on?"PLAY DIRECT":"ENABLE ARP");
        TIP("KNOB1 / KNOB2","ORDER / RATE");
        TIP("KNOB3 / KNOB4","OCTAVES / GATE");
        TIP("SELECT OR OCT- OCT+","CHOOSE LAYER");
        TIP("OP5 TO POLY","TOGGLE LAYERS");
        TIP("ALGORITHM","FILL LENGTH");
        TIP("REC","QUEUE / CANCEL FILL");
        break;
    case PAGE_SEQ:
        title="SEQ";
        if(seq_layer==4){
            TIP("WHITE KEYS","PLAY DRONE");
            TIP("KNOB4 / OCT- OCT+","CHOOSE LAYER");
            TIP("SEQ","BACK TO LIST");
        }else if(!seq_layer && draft.ready){
            TIP("KNOB1","NEW RHYTHM");
            TIP("KNOB2 RIGHT",groove_enabled&GROOVE_DRUMS?"LISTEN IN MIX":"HEAR TWO BARS");
            TIP("KNOB3 RIGHT","APPLY RHYTHM");
            TIP("KNOB2/KNOB3 LEFT","CANCEL");
            TIP("TAP STEP","CHANGE HIT");
            TIP("LEAVE SEQ","DISCARD PREVIEW");
            TIP("REC AFTER APPLY","UNDO");
        }else{
            TIP("TAP STEP",seq_layer?"NOTE / REST / TIE":"TOGGLE HIT");
            TIP("HOLD STEP","TURN KNOB1-KNOB4");
            if(!seq_layer){
                TIP("SELECT","CHOOSE DRUM");
                TIP("OP5 TO POLY","MUTE LANES");
                TIP("LFO + BLACK KEY","SOLO LANE");
                TIP("ENV","NEXT STEP BANK");
            }
            if(held_seq_step<16)TIP("REC","CLEAR STEP EDIT");
            else{
                TIP("REC / SEL","UNDO / REDO");
                TIP("SEQ + OCT- OCT+","COPY / PASTE");
                if(!seq_layer)TIP("SEQ + SEL","MUTE GROUPS");
                else TIP("KNOB4 / OCT- OCT+","CHOOSE LAYER");
            }
        }
        break;
    case PAGE_HOME: case PAGE_STAGE: case PAGE_MIX: case PAGE_FX:
        if(page==PAGE_MIX && mix_calibration){
            title="ENCODERS";
            TIP("KNOB1-KNOB4","COUNT CLICKS");
            TIP("AUDIO MAX","PEAK BLOCK TIME");
            TIP("REC / SEL","BACK TO MIXER");
            break;
        }
        title=page==PAGE_STAGE?"MAP":page==PAGE_MIX?"MIXER":"LIST";
        TIP("EDIT",sound_bank()?"PREVIOUS BANK":"SOUND BANK");
        TIP("EDIT + KNOB1-KNOB4","TEMPORARY MIX");
        TIP("EDIT + FX","DETAILED EDIT");
        TIP("FX / FX + SELECT","CYCLE / PICK BANK");
        TIP("LFO / ENV","LFO TYPE / ENV");
        TIP("HOLD LFO / ENV","SOLO / MUTE");
        if(knob_bank==BANK_LFO)TIP("KNOB1-KNOB4","ROUTE DEST DEPTH RATE");
        else if(knob_bank==BANK_ENV)TIP("EDIT + ENV","LINK / EDIT ENV");
        else if(knob_bank==BANK_COLOR)TIP("COLOR","GLOBAL TONE");
        else TIP("OP1-OP4","CHOOSE SCENE");
        if(page==PAGE_STAGE){
            TIP("SEL",map_static?"SHOW LIVE VIEW":"SHOW STATIC VIEW");
            TIP("TAP / HOLD REC","SCOPE / MOTION");
            footer="VIEW ONLY    SOUND KEEPS MOVING";
        }else if(page==PAGE_MIX){
            TIP("SEL / REC","MIX MENU / MIX A B");
            TIP("OCT- OCT+",sound_bank()?"CHOOSE LAYER":"TEMPO");
        }else{
            TIP("TAP / HOLD REC","TAKE / SKIN");
            TIP("SEL",take_active?"KEEP TAKE":"SCALE");
            footer=take_active?"REC CANCELS THE TAKE":"WHITE KEYS PLAY   SELECT LAYER";
        }
        break;
    case PAGE_EDIT:
        title="EDIT";
        TIP("SELECT","CHOOSE PARAMETER");
        TIP("KNOB1-KNOB4","CHANGE VALUES");
        TIP("ALGORITHM","SWITCH MODE");
        TIP("OCT- OCT+","CHANGE LAYER");
        TIP("FX / SEL","MIXER / ENV");
        TIP("LFO / ENV","ROUTES / ENV");
        TIP("REC","OPEN TOOLS");
        TIP("EDIT","RETURN TO PLAY");
        break;
    case PAGE_MIDI:
        title="MIDI";
        TIP("SELECT","CHOOSE TARGET");
        TIP("OCT+","LEARN");
        TIP("ENV","CLEAR ASSIGNMENT");
        TIP("OCT-","CANCEL OR BACK");
        break;
    case PAGE_MIX_TOOLS:
        title="MIX MENU";
        TIP("SELECT","CHOOSE TOOL");
        TIP("SEL","CONFIRM");
        TIP("OCT- OCT+","TEMPO");
        TIP("REC","BACK TO MIXER");
        break;
    case PAGE_ADVANCED:
        title="ADVANCED";
        if(native_tab){
            if(!native_view){
                TIP("SELECT","CHOOSE TOOL");
                TIP("OCT+","OPEN");
                TIP("OCT-","BACK TO GLO");
                TIP("RC1 MODES","RESTART REQUIRED");
            }else if(native_row==NATIVE_USB){
                TIP("SELECT","CHOOSE USB ROUTE");
                TIP("OCT+","APPLY");
                TIP("OCT-","CANCEL OR BACK");
                TIP("MASTER","SETS USB LEVEL");
                TIP("MUTE USB","SPEAKERS STAY ON");
            }else{
                if(native_row<NATIVE_MIX)TIP("SELECT","CHANGE VIEW");
                else if(native_row<NATIVE_MIDI)TIP("SELECT","CHOOSE LAYER");
                if(native_row>=NATIVE_MIX)TIP("KNOB1-KNOB4",native_row==NATIVE_MIDI?"SEND CC 16 TO 19":"EDIT VALUES");
                if(native_row==NATIVE_PHASE)TIP("MONO","VERTICAL");
                TIP("OCT-","BACK TO ADVANCED");
            }
            break;
        }
        TIP("SELECT","CHOOSE MODE");
        TIP("OCT-","CANCEL OR BACK");
        TIP("OCT+",advanced_confirm?"CONFIRM RESTART":"REVIEW RESTART");
        TIP("AFTER RESTART",advanced_row==ADV_WIFI?"WI-FI CONTROLS":"AUDIO ROUTER CONTROLS");
        if(advanced_row==ADV_BT){
            TIP("ALGORITHM","ENABLE BLUETOOTH");
            TIP("SAVE","APPLY CHANGES");
            TIP("HOLD OCT+","PAIR PHONE");
        }else if(advanced_row==ADV_WIFI){
            TIP("OCT+","JOIN WPA2 NETWORK");
            TIP("PLAY/STOP","LISTEN ON LOCAL WI-FI");
            TIP("SAVE","REVIEW NETWORK REMOVAL");
        }else if(advanced_row==ADV_MIXER){
            TIP("KNOB1 / KNOB2","USB / BLUETOOTH INPUT");
            TIP("KNOB3","USB OUTPUT LEVEL");
            TIP("PLAY/STOP","MUTE MASTER");
        }else if(advanced_row==ADV_USB){
            TIP("ALGORITHM","CHOOSE USB SOURCE");
            TIP("SAVE","APPLY ROUTING");
            TIP("GLO","OPEN ROUTER MIXER");
        }else if(advanced_row==ADV_EQ || advanced_row==ADV_DYNAMICS){
            TIP("HOLD FX","TOGGLE WHOLE CHAIN");
            TIP("SEL","BYPASS THIS EFFECT");
            if(advanced_row==ADV_EQ)TIP("SELECT","CHOOSE BAND OR GAIN");
            else TIP("EDIT","CHOOSE DYNAMICS MODE");
        }else if(advanced_row==ADV_MIDI){
            TIP("ALGORITHM","ENABLE MIDI");
            TIP("SAVE","APPLY SETTINGS");
            TIP("REC","START WITH USB CONNECTED");
        }else{
            TIP("HOME","NEXT VIEW");
            TIP("SELECT","CHOOSE SOURCE");
            TIP("EDIT","SCALE AND COLORS");
        }
        TIP("HOME + GLO","HOLD THEN RELEASE TO EXIT");
        break;
    case PAGE_GLO:
        title="GLOBAL";
        TIP("SELECT","CHOOSE ROW");
        TIP("OCT-",global_confirmation?"CANCEL":"BACK TO LIST");
        TIP("PRESETS","CHANGE CITY");
        if(global_row==GLO_MONITOR){
            TIP("ALGORITHM","TOGGLE KEY MONITOR");
            TIP("OFF","RECORD WITHOUT PREVIEW");
            TIP("PLAYBACK","STAYS AUDIBLE");
            TIP("POWER ON","MONITOR ON");
        }else if(global_row==GLO_ADVANCED)TIP("OCT+","OPEN ADVANCED");
        else if(global_row==GLO_MIDI)TIP("OCT+","OPEN MIDI LEARN");
        else if(global_row==GLO_SYSTEM)TIP("OCT+","OPEN SYSTEM");
        else if(global_row!=GLO_CREATE && global_row!=GLO_DELETE)
            TIP("ALGORITHM",global_row==GLO_RESET?"CHOOSE RESET SCOPE":"CHANGE VALUE");
        if(global_row>=GLO_CREATE && global_row<=GLO_RESET)TIP("OCT+",global_confirmation?"CONFIRM":"REVIEW");
        break;
    case PAGE_SAVE:
        title="SAVE";
        TIP("SELECT","CHOOSE ROW");
        TIP("PRESETS","CHANGE CITY");
        if(save_row==SAVE_MAIN && !legacy_main)TIP("ALGORITHM","ONE OR ALL CITIES");
        if(save_row==SAVE_POINT && point_present[RETURN_POINT_KIND] && point_available[RETURN_POINT_KIND])
            TIP("ALGORITHM","CHOOSE ACTION");
        TIP("OCT+","REVIEW ACTION");
        if(legacy_main)TIP("SAVE ALL","CONVERT TO MGR7");
        else TIP("SAVE ALL","RESUME AUTOSAVE");
        TIP("SAVE","RETURN TO LIST");
        break;
    case PAGE_SCL:
        title="SCALE";
        TIP("KNOB1","SET ROOT NOTE");
        TIP("KNOB2","MAJOR OR MINOR");
        TIP("WHITE KEYS","SET ROOT NOTE");
        TIP("REC","FINE TUNING");
        TIP("SEL","RETURN TO LIST");
        break;
    case PAGE_LAB:
        title=lab_names[lab_tab];
        if(lab_uses_layer())TIP("OCT- OCT+","CHANGE LAYER");
        if(lab_tab==LAB_MATRIX){
            TIP("SELECT","CHOOSE SLOT");
            TIP("LFO","NEXT SOURCE");
            TIP("KNOB1 / KNOB2","ROUTE / TARGET");
            TIP("KNOB3 / KNOB4","DEPTH / RATE");
        }else if(lab_tab==LAB_ENV){
            TIP("KNOB1-KNOB4","SHAPE ENVELOPE");
            TIP("SELECT","CHANGE CURVE");
            TIP("ALGORITHM","CHANGE AMOUNT");
            TIP("SEL","LINK / VIEW ROUTE");
        }else if(lab_tab==LAB_TUNE){
            TIP("SELECT","CHOOSE NOTE");
            TIP("KNOB1","TUNE IN CENTS");
            TIP("TUNING","ALL PITCHED LAYERS");
        }else if(lab_tab==LAB_GROUPS){
            TIP("SELECT","CHOOSE SCENE");
            TIP("KNOB1 RIGHT","STORE MUTES");
            TIP("KNOB1 LEFT","CLEAR GROUP");
            TIP("KNOB2","RECALL MUTES");
            TIP("MUTES","DRUM LANES ONLY");
        }else if(lab_tab==LAB_STUDIO){
            TIP("SELECT","CHANGE BANK");
            TIP("KNOB1-KNOB4","CHANGE VALUES");
            TIP("SETTINGS","WHOLE PROJECT");
        }else if(lab_tab==LAB_LIVE){
            TIP("METERS","LAYER LEVELS");
            TIP("PEAK","MASTER LIMITER");
        }else if(lab_tab==LAB_SYSTEM){
            TIP("SELECT",system_details?"AUDIO TEST":"DEVICE DETAILS");
            TIP("OCT+","RESET AUDIO METERS");
            if(!system_details && !project_mode && !safe_boot){
                TIP("KNOB1 RIGHT","TEMPORARY STEPS");
                TIP("KNOB1 LEFT","SAVED STEPS ONLY");
                TIP("KNOB2 RIGHT","ENABLE PROJECT");
            }else{
                TIP("HEADROOM","FREE AUDIO TIME");
                TIP("LATE BLOCKS","MISSED DEADLINES");
            }
            TIP("OCT-","BACK TO GLO");
            break;
        }else{
            TIP("TRACE","FULL MIX WAVEFORM");
            TIP("BARS","FREQUENCY SPECTRUM");
            TIP("LEFT / RIGHT","PEAK LEVELS");
        }
        if(lab_tab!=LAB_ENV)TIP("SEL","BACK");
        TIP("REC","NEXT TOOL");
        TIP("HOLD REC","CHOOSE TOOL");
        break;
    }
#undef TIP
    panel_header(title,ink);
    panel_context("HELP",ink);
    const int pitch=count>7?19:count>6?23:28;
    for(unsigned i=0;i<count;i++){
        const int y=41+pitch*i;
        panel_row(y,pitch-2,false,ink);
        panel_text(13,y+pitch/2+2,1,ink,ALIGN_LEFT,rows[i].control);
        panel_text(227,y+pitch/2+2,1,C_WHITE,ALIGN_RIGHT,rows[i].action);
    }
    panel_hint(footer,PANEL_OFF);
}
