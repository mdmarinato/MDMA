/* SPDX-License-Identifier: GPL-3.0-only */
/* One screen, six pairs at most. The manual carries the longer combinations. */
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
        title="ARP";
        if(learn_armed || perf_focus==PERF_MIDI){
            TIP("SELECT","TARGET");
            TIP("SEL",learn_armed?"CANCEL":"LEARN");
            TIP("ENV","CLEAR CC");
        }else if(perf_focus==PERF_CHAIN){
            TIP("BLACK 1-4","ADD");
            TIP("BLACK 9","CLEAR");
            TIP("BLACK 10",chain_run?"STOP":"RUN");
            TIP("LFO","UNDO");
        }else{
            TIP("PRESETS","SOUND");
            TIP("WHITE","PLAY");
            TIP("BLACK 11","ON / OFF");
            TIP("SEL","LEARN CC");
        }
        TIP("ALGO","FILL LEN");
        TIP("REC","FILL");
        break;
    case PAGE_SEQ:
        title=layer_label[seq_layer];
        if(held_seq_step<16 && seq_layer!=4){
            if(seq_layer){
                TIP("K1","NOTE");
                TIP("K2","MODE");
                TIP("K3","OCTAVE");
                TIP("K4","RESET");
            }else{
                TIP("ENV","BANK");
                TIP("K1 - K4","VALUES");
            }
            TIP("REC","CLEAR");
        }else{
            TIP("K4","LAYER");
            TIP("ALGO","VARIATION");
            if(!seq_layer){
                TIP("SELECT","LANE");
                TIP("WHITE","STEP");
                TIP("ENV","BANK");
            }else if(seq_layer==4){
                TIP("WHITE","PLAY");
                TIP("EDIT","TONE");
            }else TIP("HOLD KEY","EDIT STEP");
            TIP("REC","UNDO");
        }
        break;
    case PAGE_EDIT:
        title="EDIT";
        TIP("SELECT","ROW");
        TIP("K1 - K4","VALUES");
        TIP("ALGO","MODE");
        TIP("OCT +/-","LAYER");
        TIP("REC","MATRIX");
        TIP("EDIT","LIST");
        break;
    case PAGE_GLO:
        title="GLOBAL";
        TIP("SELECT","ROW");
        TIP("PRESETS","CITY");
        if(global_row!=GLO_CREATE && global_row!=GLO_DELETE)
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
            TIP("ALGO","SAVE/LOAD");
        TIP("OCT+","REVIEW");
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
            TIP("PRESETS","LAYER");
            TIP("K1 / K2","FROM / TO");
            TIP("K3 / K4","AMT / HZ");
        }else if(lab_tab==LAB_ENV){
            TIP("PRESETS","LAYER");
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
        }else if(lab_tab==LAB_SYSTEM){
            TIP("K1 +","RAM STEPS");
            TIP("K1 -","SAVED");
        }else{
            TIP("TRACE","WAVE");
            TIP("BARS","SPECTRUM");
            TIP("L / R","PEAKS");
        }
        TIP("REC","NEXT");
        TIP("HOME","LIST");
        break;
    default:
        if(page==PAGE_MIX && mix_calibration){
            title="ENCODERS";
            TIP("K1 - K4","MEASURE");
            TIP("REC","MIXER");
            break;
        }
        title=page==PAGE_STAGE?"MAP":page==PAGE_MIX?"MIXER":"LIST";
        TIP("PRESETS","CITY");
        TIP("SELECT","LAYER");
        TIP("ALGO","VARIATION");
        TIP("FX","BANK");
        TIP("REC",page==PAGE_MIX?"ENCODERS":page==PAGE_STAGE?"SCOPE":"SKIN");
        TIP("HOME",page==PAGE_MIX?"LIST":page==PAGE_STAGE?"MIXER":"MAP");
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
