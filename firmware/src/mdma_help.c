/* SPDX-License-Identifier: GPL-3.0-only */
/* Help is a read-only overlay. The verbs below follow the same button
 * meanings as the panel, including the selected bank and pending rhythm. */
typedef struct { const char *control, *action; } ControlHint;
static const char *session_knob_help(void)
{
    if(knob_bank==BANK_ENV)return "ATTACK DECAY SUSTAIN RELEASE";
    if(knob_bank==BANK_LFO)return "SHAPE PHASE DEPTH RATE";
    if(knob_bank==BANK_FX)return "REVERB DELAY PHASER DRIVE";
    if(knob_bank==BANK_EQ)return "LOW LOW-MID HIGH-MID HIGH";
    if(knob_bank==BANK_SOUND)return vocal_list()?"PITCH SPEED CLARITY LEVEL":"LEVEL TONE LOW EQ HIGH EQ";
    return "VOLUME PAN FILTER RES";
}
static void panel_help(void)
{
    const uint16_t ink=layer_ink[page==PAGE_SEQ?seq_layer:selected_layer];
    const char *title="LIST",*footer="RELEASE GLO TO RETURN";
    ControlHint rows[9];
    unsigned count=0;
#define TIP(key, action) do { \
    if(count<sizeof rows/sizeof rows[0])rows[count++]=(ControlHint){key,action}; \
} while(0)
    if(fx_held && gesture_active){
        title="LIVE FX";
        TIP("FX HELD","LIVE EFFECT ACTIVE");
        TIP("RELEASE FX","END LIVE EFFECT");
        TIP("KNOBS","PAUSED WHILE IN HELP");
        TIP("RELEASE GLO","RETURN TO CONTROLS");
    }else if(seq_browse){
        title="SEQ";
        TIP("SELECT / KNOB 4","CHOOSE LAYER");
        TIP("OCT- OCT+","CHOOSE LAYER");
        TIP("ALGORITHM","PUNCH / LOOP / BEAT");
        TIP("SEL",sample_editor() && !creative_ready()?"OPEN CAPTURE":"EDIT STEPS");
        TIP("SEQ / HOME","RETURN TO LIST");
    }else switch(page){
    case PAGE_PERF:
        title="ARP";
        if(arp_target && arp_session_blocked){
            const char *reason=session_arp_block_reason(arp_target==ARP_SAMPLE);
            TIP("WHITE KEYS","BLOCKED");
            TIP("SEL",reason?reason:"ENABLE ARP");
        }else{
            TIP("WHITE KEYS",arp_on?"HOLD A CHORD":"PLAY NOTES");
            TIP("SEL",arp_on?"PLAY DIRECT":"ENABLE ARP");
        }
        TIP("KNOBS 1 / 2","ORDER / RATE");
        if(arp_target){
            TIP("KNOBS 3 / 4","OCTAVES / GATE");
            TIP("SELECT OR OCT- OCT+","CHOOSE LAYER");
            TIP("ARP","BACK / RELEASE HIT");
        }else{
            TIP("KNOBS 3 / 4","OCTAVES / GATE");
            TIP("SELECT OR OCT- OCT+","CHOOSE LAYER");
        }
        TIP("BLACK 11","ALL LAYERS ON / OFF");
        TIP("BLACK 5 TO 10","TOGGLE LAYERS");
        TIP("ALGORITHM","FILL LENGTH");
        TIP("REC","QUEUE / CANCEL FILL");
        break;
    case PAGE_VOCAL_SEQ:
        title="VOCAL";
        TIP("ALGORITHM","PUNCH / LOOP / BEAT");
        if(vocal_mode==VOCAL_BEAT){
            TIP("SELECT","CHOOSE BEAT STEP");
            TIP("OCT+ / WHITE KEY","TOGGLE BEAT HIT");
            TIP("KNOB 1","STEP PITCH -12 TO +12");
        }else TIP("BEAT ONLY","EDIT WORD STEPS");
        TIP("SEL","VOCAL ON / OFF");
        TIP("PLAY","TOGGLE DRUMS AND BASS");
        TIP("SEQ + SELECT","CHOOSE LAYER");
        TIP("SEQ / OCT-","BACK TO LIST");
        TIP("ARP","PLAY ONE WORD PER HIT");
        break;
    case PAGE_SEQ:
        title="SEQ";
        if(seq_layer==4){
            TIP("WHITE KEYS","PLAY DRONE");
            TIP("KNOB 4 / OCT- OCT+","CHOOSE LAYER");
            TIP("SEQ","BACK TO LIST");
        }else if(!seq_layer && draft.ready){
            TIP("KNOB 1","NEW RHYTHM");
            TIP("KNOB 2 RIGHT",groove_enabled&GROOVE_DRUMS?"LISTEN IN MIX":"HEAR TWO BARS");
            TIP("KNOB 3 RIGHT","APPLY RHYTHM");
            TIP("KNOB 2 OR 3 LEFT","CANCEL");
            TIP("TAP STEP","CHANGE HIT");
            TIP("LEAVE SEQ","DISCARD PREVIEW");
            TIP("REC AFTER APPLY","UNDO");
        }else{
            TIP("TAP STEP",seq_layer?"NOTE / REST / TIE":"TOGGLE HIT");
            TIP("HOLD STEP","TURN KNOBS TO EDIT");
            if(!seq_layer){
                TIP("SELECT","CHOOSE DRUM");
                TIP("BLACK 5 TO 10","MUTE LANES");
                TIP("LFO + BLACK KEY","SOLO LANE");
                TIP("ENV","NEXT STEP BANK");
            }
            if(held_seq_step<16)TIP("REC","CLEAR STEP EDIT");
            else{
                TIP("REC / SEL","UNDO / REDO");
                TIP("SEQ + OCT- OCT+","COPY / PASTE");
                if(!seq_layer)TIP("SEQ + SEL","MUTE GROUPS");
                else TIP("KNOB 4 / OCT- OCT+","CHOOSE LAYER");
            }
        }
        break;
    case PAGE_HOME: case PAGE_STAGE: case PAGE_MIX: case PAGE_FX:
        if(vocal_list() || sample_list()){
            const bool voice=vocal_list();
            title=voice?"VOCAL":"SAMPLE";
            if(vocal_typing){
                TIP("SELECT","CHOOSE A LETTER");
                TIP("OCT+","INSERT OR CONFIRM");
                TIP("ENV","DELETE LAST LETTER");
                TIP("REC","CLEAR TEXT");
                TIP("SEL","APPLY AND PLAY");
                TIP("OCT-","DISCARD CHANGES");
                TIP("FX / SEQ","COPY / PASTE TEXT");
                TIP("PRESETS","CITY AND DRAFT");
                break;
            }
            const bool other=page==PAGE_STAGE || page==PAGE_MIX;
            TIP("K1-K4",session_knob_help());
            TIP("EDIT / EDIT + FX",voice?"OPEN PHRASE":creative_ready()?"OPEN CLIP":"OPEN CAPTURE");
            TIP("ALGORITHM",knob_bank==BANK_LFO?"LFO SLOT A-D":"PUNCH / LOOP / BEAT");
            TIP("ENV / LFO","ENVELOPE / LFO");
            if(other){
                TIP("SEL",page==PAGE_MIX?"MIX MENU":"STATIC / LIVE VIEW");
                TIP("REC",page==PAGE_MIX?"STORE MENU":"SCOPE / HOLD MOTION");
            }else{
                TIP("SEL",voice?"VOCAL ON / OFF":creative_state()==CREATIVE_CAPTURE?
                    "RETURN TO CAPTURE":creative_ready()?"MUTE / RESUME":"OPEN RADIO");
                TIP("REC",voice?"OPEN PHRASE":"OPEN CAPTURE");
            }
            TIP("PLAY","TOGGLE DRUMS AND BASS");
            if(voice || creative_ready())TIP("SEQ",voice?"VOCAL PATTERN":creative_bar()?"LOOP GATE":"CHOP PATTERN");
            break;
        }
        if(page==PAGE_MIX && mix_calibration){
            title="ENCODERS";
            TIP("KNOBS 1 TO 4","COUNT CLICKS");
            TIP("AUDIO MAX","PEAK BLOCK TIME");
            TIP("REC / SEL","BACK TO MIXER");
            TIP("OCT-","BACK TO MIX MENU");
            break;
        }
        title=page==PAGE_STAGE?"MAP":page==PAGE_MIX?"MIXER":"LIST";
        TIP("EDIT / EDIT + FX",sound_bank()?"BACK / DETAIL":"SOUND / DETAIL");
        TIP("HOLD FX + KNOBS","LIVE MASTER FX");
        TIP("PLAY","TOGGLE DRUMS AND BASS");
        TIP("FX / FX + SELECT","CYCLE / PICK BANK");
        if(page==PAGE_HOME)TIP("DOUBLE GLO / FX","ADVANCED / TOOLS");
        else TIP("DOUBLE FX","OPEN TOOLS");
        TIP("LFO / ENV","ROUTES / ENVELOPE");
        if(page==PAGE_MIX)footer="HOLD LFO / ENV TO SOLO / MUTE";
        else if(page==PAGE_STAGE)TIP("OCT- OCT+",sound_bank()?"CHOOSE LAYER":"TEMPO");
        else TIP("HOLD LFO / ENV","SOLO / MUTE");
        if(knob_bank==BANK_LFO)TIP("ALGORITHM","ROUTE A TO D");
        else if(knob_bank==BANK_ENV)TIP("EDIT + ENV","LINK / EDIT ENVELOPE");
        else if(knob_bank==BANK_COLOR)TIP("COLOR","GLOBAL TONE");
        else TIP("BLACK 1-4 / 5-10","SCENE / LAYERS");
        if(page==PAGE_STAGE){
            TIP("SEL",map_static?"SHOW LIVE VIEW":"SHOW STATIC VIEW");
            footer="TAP REC FOR SCOPE   HOLD FOR MOTION";
        }else if(page==PAGE_MIX){
            TIP("SEL / REC","MIX MENU / STORE MENU");
            TIP("OCT- OCT+",sound_bank()?"CHOOSE LAYER":"TEMPO");
        }else{
            TIP("TAP REC","RECORD OR CANCEL TAKE");
            footer=take_active?"OCT- CANCELS   OCT+ KEEPS TAKE":"SEL SCALE   SELECT LAYER";
        }
        break;
    case PAGE_EDIT:
        title="EDIT";
        TIP("SELECT KNOB","CHOOSE PARAMETER");
        TIP("KNOBS 1 TO 4","CHANGE VALUES");
        TIP("ALGORITHM","SWITCH MODE");
        TIP("OCT- OCT+","CHANGE LAYER");
        TIP("FX / SEL","MIXER / ENVELOPE");
        TIP("LFO / ENV","ROUTES / ENVELOPE");
        TIP("REC","OPEN TOOLS");
        TIP("EDIT","RETURN TO PREVIOUS PAGE");
        break;
    case PAGE_MIDI:
        title="MIDI";
        TIP("SELECT",learn_armed?"CANCEL AND CHANGE TARGET":"CHOOSE TARGET");
        TIP("PRESETS","CHANGE CITY");
        if(learn_armed)TIP("WAITING","MOVE A MIDI KNOB");
        else TIP("OCT+","LEARN");
        TIP("OCT-",learn_armed?"CANCEL":"BACK");
        TIP("ENV","CLEAR ASSIGNMENT");
        TIP("GLO","GLOBAL");
        break;
    case PAGE_MIX_TOOLS:
        title="MIX.MENU";
        TIP("SELECT","CHOOSE TOOL");
        TIP("OCT+","CONFIRM");
        TIP("REC / OCT-","BACK TO MIXER");
        TIP("STORE A / B","COPY MIX TO RAM");
        TIP("RECALL A / B","APPLY STORED MIX");
        TIP("MIX","8 STRIPS: LEVELS, FX, EQ");
        TIP("POWER OFF","CLEARS BOTH MIXES");
        break;
    case PAGE_ADVANCED:
        title=advanced_detail?advanced_heading():advanced_fx_menu?"TOOLS":"ADVANCED";
        if(advanced_detail && advanced_row==ADV_MONITOR){
            title="MONITOR";
            TIP("SELECT","CHOOSE REPORT");
            TIP("KNOB 1","USB / TRS / BLE");
            TIP("ENV","RESET PORT COUNTERS");
            TIP("CLOCK","ARRIVAL JITTER");
            TIP("SYNC","500 MS TIMEOUT");
            TIP("TRAFFIC","BURSTS / REPEATS");
            TIP("HELD KEYS","CHECK LONG NOTES");
            TIP("OCT-","BACK");
            break;
        }
        if(sample_editor()){
            title="SAMPLE";
            if(creative_state()==CREATIVE_CAPTURE){
                TIP("SAMPLE",creative_bar_waiting()?"WAITING FOR DOWNBEAT":"RECORDING");
                TIP("K1 TO K3","LOCKED DURING TAKE");
                TIP("K4 BT FADE","LOCAL / BLUETOOTH MONITOR");
                TIP("BLACK KEYS","SCENES / MUTES");
                TIP("OCT-","CANCEL TAKE");
                TIP("HOME","LEAVE CAPTURE RUNNING");
                break;
            }
            if(sample_bank==SAMPLE_CAPTURE || !creative_ready()){
                TIP("K1 CHOP","0.37S / NORMAL GRAIN LORENZ");
                TIP("K2 LOOP","ONE BAR / AS IS WARM DARK");
                TIP("K3 INPUT","RADIO UDP / BT / USB");
                TIP("K4 BT FADE","LOCAL / BLUETOOTH MONITOR");
                TIP("BLACK KEYS","SCENES / MUTES");
                TIP("PLAY","TOGGLE DRUMS AND BASS");
                TIP("REC","RECORD / CONFIRM");
                TIP("SELECT","CHOP / LOOP");
                TIP("ALGORITHM","CHANGE SELECTED STYLE");
                if(creative_ready())TIP("EDIT","OPEN RECORDED CLIP");
            }else if(creative_bar() && sample_bank!=SAMPLE_STEPS){
                TIP("ALGORITHM","NEXT TAKE: LOOP / CHOP");
                TIP("KNOB 1","SAMPLE LEVEL");
                TIP("KNOB 2","TONE");
                TIP("KNOBS 3 / 4","LOW / HIGH EQ");
                TIP("SEL","PLAY / MUTE");
                TIP("REC","OPEN CAPTURE");
                TIP("ENV THEN OCT+","CLEAR CLIP");
            }else if(sample_bank==SAMPLE_STEPS){
                TIP("ALGORITHM","FREE / DERIVE / USER");
                if(sample_pattern.mode==SAMPLE_USER){
                    TIP("SELECT","STEP 1 TO 16");
                    TIP("K1 / OCT+ / KEYS","HIT ON / OFF");
                    if(creative_bar())TIP("KNOB 4","STEP LEVEL / NO RETRIGGER");
                    else TIP("KNOBS 2 TO 4","SLICE PITCH LEVEL");
                }else if(sample_pattern.mode==SAMPLE_DERIVE){
                    TIP("DERIVE","DRUM PATTERN GATE");
                    TIP("KNOB 4","DERIVE VARIATION");
                }else TIP("FREE","NO STEP GATE");
                TIP("SEL","PLAY / MUTE SAMPLE");
                TIP("SEQ + SELECT","CHOOSE LAYER");
                TIP("SEQ","RETURN TO CHOP");
            }else{
                TIP("EDIT","CHOP / SOUND");
                TIP("ALGORITHM","NEXT TAKE: LOOP / CHOP");
                TIP("SOUND SELECT","NORMAL/GRAIN/LORENZ");
                TIP("KNOBS 1 TO 4","EDIT LABELLED VALUES");
                TIP("SEL","PLAY / MUTE");
                TIP("SEQ","PATTERN");
                TIP("REC","OPEN CAPTURE");
                TIP("ENV THEN OCT+","CLEAR CLIP");
            }
            if(creative_ready())TIP("FX","SAMPLE EFFECTS");
            TIP("OCT-","CANCEL OR BACK");
            break;
        }
        if(advanced_detail && advanced_row==ADV_SCENES){
            TIP("SELECT","OFF / WALK / RANDOM");
            TIP("OCT+","APPLY MODE");
            TIP("OCT-","BACK");
            TIP("K1-K4","LIVE");
            TIP("KNOB 1","BARS PER CHANGE");
            TIP("KNOB 2","CHANGE CHANCE");
            TIP("KNOB 3","SCENE RANGE");
            TIP("KNOB 4","REPEATABLE SEED");
            TIP("SYNC","FOLLOWS GLO CLOCK");
            break;
        }
        if(advanced_fx_menu && !advanced_detail){
            title="TOOLS";
            TIP("SELECT","CHOOSE TOOL");
            TIP("PRESETS","CHANGE CITY");
            TIP("OCT+","OPEN TOOL");
            TIP("OCT-","RETURN TO INSTRUMENT");
            break;
        }
        if(advanced_fx_menu && advanced_row==ADV_CITY_TEMPO){
            title="TEMPO";
            TIP("KNOB1","SET CITY BPM");
            TIP("KNOB2","GLOBAL BPM RELEASE");
            TIP("KNOB3","GLOBAL SWING");
            TIP("PRESETS","CHANGE CITY");
            TIP("OCT-","RETURN TO TOOLS");
            break;
        }
        if(!advanced_detail){
            TIP("SELECT","CHOOSE SECTION");
            TIP("OCT+","OPEN SECTION");
            TIP("PRESETS","CHANGE CITY");
            TIP("OCT- / GLO","GLOBAL SETTINGS");
            TIP("HOME","RETURN TO INSTRUMENT");
            break;
        }
        TIP("OCT-","CANCEL OR GO BACK");
        TIP("PRESETS","CHANGE CITY");
        if(advanced_row==ADV_CITY_SOUND && advanced_detail){
            TIP("SELECT","BASS, LEAD OR LAYER EDIT");
            TIP("KNOB 1 / 2","BASS / LEAD");
            if(city_sound_row==SOUND_EDIT)TIP("OCT+","OPEN LAYER EDIT");
            else TIP("ALGORITHM","HOLD / ALIEN");
        }else if(advanced_row==ADV_BATTERY){
            TIP("LEVEL","ESTIMATED PERCENTAGE");
            TIP("POWER","CHARGER STATUS");
            TIP("USB POWER","CHARGE NOT REPORTED");
        }else if(advanced_row==ADV_BT){
            TIP("SELECT","MODE WHEN OFF");
            TIP("OCT+",bt_role==BT_HEADPHONES?"SCAN OR CONNECT":bt_role==BT_MIDI?"ENABLE BLE MIDI":"ENABLE OR PAIR");
            TIP("ENV","DISABLE BLUETOOTH");
        }else if(advanced_row==ADV_WIFI){
            if(net.screen==NET_NAME || net.screen==NET_PASS){
                TIP("SELECT","LETTER, DELETE OR DONE");
                TIP("OCT+","CHOOSE");
                TIP("DONE",net.screen==NET_NAME?"CONTINUE TO PASSWORD":"JOIN NETWORK");
            }else if(net.screen==NET_FORGET){
                TIP("OCT+","CONFIRM FORGET");
            }else if(net.screen==NET_ACTION){
                TIP("SELECT","JOIN, EDIT OR FORGET");
                TIP("OCT+","CHOOSE");
            }else{
                TIP("SELECT","CHOOSE NETWORK OR ACTION");
                TIP("OCT+","OPEN SELECTED ROW");
                if(net.state==NET_CONNECTED){
                    TIP("OPEN RADIO","LINK AND CODE IN RADIO");
                    TIP("UDP AUDIO","SEND FROM COMPUTER");
                }else TIP("SCAN / ENTER NAME","FIND A NETWORK");
            }
        }else if(advanced_row==ADV_RADIO){
            if(radio_screen==RADIO_KEYBOARD){
                TIP("SELECT","CHOOSE CHARACTER");
                TIP("OCT+","INSERT CHARACTER");
                TIP("SEL","SEARCH");
                TIP("ENV / REC","DELETE OR CLEAR");
            }else if(radio_screen==RADIO_RESULTS){
                TIP("SELECT","CHOOSE STATION");
                TIP("OCT+","PLAY THE CHOSEN RESULT");
                TIP("OCT-","RETURN TO SEARCH");
            }else if(!hub_active()){
                TIP("OCT+",net.state==NET_CONNECTED && net.ip?"START RADIO":"OPEN WI-FI");
                TIP("PHONE OR PC","SAME PRIVATE NETWORK");
                TIP("KNOB 1","RADIO VOLUME 0 TO 100%");
                TIP("REC","OPEN CAPTURE");
            }else{
                TIP("OCT+","SEND CHOICE OR SEARCH");
                TIP("BROWSER","ENTER DISPLAY CODE");
                TIP("SELECT","STATION OR BACKUP");
                TIP("KNOB 1","RADIO VOLUME 0 TO 100%");
                if(hub_connected())TIP("PLAY + HOME","PAUSE / RESUME RADIO");
                TIP("REC","OPEN CAPTURE");
                TIP("ENV","CLOSE RADIO");
            }
        }else if(advanced_row==ADV_USB){
            TIP("KNOB 1",deck_link.lost?"LOCKED AFTER USB LOSS":deck_link.armed?"DECK B MIDI / CC20":"USB PLAYBACK LEVEL");
            TIP("KNOB 2","USB RECORD SOURCE");
            TIP("KNOB 3","CLOCKWISE ARM / LEFT DISARM");
            if(deck_link.armed)TIP("LEAVE USB AUDIO","DISARM DECK B");
        }else{
            if(advanced_row==ADV_DYNAMICS){
                TIP("DUCK","DRUM HIT DIPS THE MIX");
                TIP("DEPTH","HOW MUCH TO LOWER");
                TIP("ATTACK","TIME TO DIP");
                TIP("RELEASE","TIME TO RECOVER");
                TIP("CURVE","RECOVERY SHAPE");
                break;
            }
            TIP(advanced_row==ADV_VISUAL?"SELECT":"SELECT / ALGO","CHOOSE 1 OF 8 LAYERS");
            if(advanced_row==ADV_FX){
                if(sample_fx_return)TIP("FX / OCT-","BACK TO SAMPLE");
                TIP("REC","STORE FX FOR SCENE");
                TIP("ENV","CLEAR SCENE FX");
                TIP("AUTO","FOLLOWS LIVE SCENE");
            }
            if(advanced_row!=ADV_VISUAL){
                TIP("KNOBS 1 TO 4","ADJUST TOP TO BOTTOM");
            }
        }
        footer="HOME RETURNS TO INSTRUMENT";
        break;
    case PAGE_GLO:
        title="GLOBAL";
        TIP("TOP WHITE KEY","PAUSE / RESUME");
        TIP("SELECT KNOB","SCROLL THROUGH ROWS");
        TIP("PRESETS","CHANGE CITY");
        if(global_row==GLO_SILENT){
            TIP("ALGORITHM","TOGGLE SILENT START");
            TIP("CHECKED","ANIMATION ONLY");
            TIP("UNCHECKED","SPEAK NAME AND MOTTO");
            TIP("WAIT","IDLE WITH RADIOS OFF");
        }else if(global_row==GLO_LAUNCH){
            TIP("OCT+","PREVIEW SCREEN SAVER");
            TIP("ANY CONTROL","RETURN TO PANEL");
        }else if(global_row>=GLO_SAVER && global_row<=GLO_SILENT){
            TIP("ALGORITHM","CHANGE VALUE");
            TIP("IDLE TIME","MINUTES WITHOUT INPUT");
            TIP("ANY CONTROL","RETURN TO PANEL");
            TIP("WAIT","IDLE WITH RADIOS OFF");
        }else if(global_row==GLO_SKIN){
            TIP("ALGORITHM","CHANGE SKIN");
            TIP("GLO ONLY","SKIN IS A GLOBAL SETTING");
            TIP("SCOPE","ALL CITIES");
        }else if(global_row==GLO_PALETTE){
            TIP("ALGORITHM","SET GLOBAL COLOR");
            TIP("RADIO","HUB MATCHES THE CITY");
            TIP("DEFAULT","FOLLOW CITY COLOR");
        }else if(global_row==GLO_MONITOR){
            TIP("ALGORITHM","TOGGLE KEY MONITOR");
            TIP("OFF","RECORD WITHOUT PREVIEW");
            TIP("PLAYBACK","STAYS AUDIBLE");
            TIP("SCOPE","ALL CITIES");
        }else if(global_row==GLO_ADVANCED)TIP("OCT+","OPEN ADVANCED");
        else if(global_row==GLO_MIDI)TIP("OCT+","LEARN MIDI KNOB");
        else if(global_row==GLO_SYSTEM)TIP("OCT+","OPEN SYSTEM");
        else if(global_row!=GLO_CREATE && global_row!=GLO_DELETE)
            TIP("ALGORITHM",global_row==GLO_RESET?"CHOOSE RESET SCOPE":"CHANGE VALUE");
        if(global_row>=GLO_CREATE && global_row<=GLO_RESET)TIP("OCT+","REVIEW CHANGE");
        TIP("DOUBLE TAP GLO","OPEN ADVANCED");
        TIP("GLO","RETURN TO LIST");
        break;
    case PAGE_SAVE:
        title="SAVE";
        TIP("SELECT KNOB","CHOOSE ROW");
        TIP("PRESETS","CHANGE CITY");
        if(save_row==SAVE_MAIN && !legacy_main)TIP("ALGORITHM","ONE OR ALL CITIES");
        if(save_row==SAVE_POINT && point_present[RETURN_POINT_KIND] && point_available[RETURN_POINT_KIND])
            TIP("ALGORITHM","CHOOSE ACTION");
        TIP("OCT+","REVIEW ACTION");
        if(legacy_main)TIP("SAVE ALL","CONVERT TO MGR7");
        else TIP("SAVE ALL","RESUME AUTOSAVE");
        TIP("SAVE","RETURN TO LIST");
        footer="SAMPLE / VOCAL NOT SAVED";
        break;
    case PAGE_SCL:
        title="SCALE";
        TIP("KNOB 1","SET ROOT NOTE");
        TIP("KNOB 2","MAJOR OR MINOR");
        TIP("WHITE KEYS","SET ROOT NOTE");
        TIP("REC","FINE TUNING");
        TIP("SEL","RETURN TO LIST");
        break;
    case PAGE_LAB:
        title=lab_names[lab_tab];
        if(tool_return==PAGE_MIX_TOOLS)TIP("OCT-","BACK TO MIX MENU");
        else if(lab_uses_layer() && lab_tab!=LAB_SCOPE)TIP("OCT- OCT+","CHANGE LAYER");
        if(lab_tab==LAB_MATRIX){
            TIP("SELECT KNOB","CHOOSE SLOT");
            if(editor_post){
                TIP("KNOBS 1 / 2","SHAPE / PHASE");
                TIP("KNOBS 3 / 4","DEPTH / RATE");
                TIP("OCT- OCT+","CHANGE LAYER");
                break;
            }
            TIP("KNOBS 1 / 2","SOURCE / TARGET");
            TIP("KNOBS 3 / 4","DEPTH / RATE");
        }else if(lab_tab==LAB_ENV){
            TIP("KNOBS 1 TO 4","SHAPE ENVELOPE");
            if(editor_post){
                TIP("OCT- OCT+","CHOOSE LAYER");
                TIP("SEL / ENV","BACK");
                break;
            }
            TIP("SELECT KNOB","CHANGE CURVE");
            TIP("ALGORITHM","CHANGE AMOUNT");
            TIP("SEL","LINK / VIEW ROUTE");
        }else if(lab_tab==LAB_TUNE){
            TIP("SELECT KNOB","CHOOSE NOTE");
            TIP("KNOB 1","TUNE IN CENTS");
            TIP("TUNING","ALL PITCHED LAYERS");
        }else if(lab_tab==LAB_GROUPS){
            TIP("SELECT KNOB","CHOOSE SCENE");
            TIP("KNOB 1 RIGHT","STORE MUTES");
            TIP("KNOB 1 LEFT","CLEAR GROUP");
            TIP("KNOB 2","RECALL MUTES");
            TIP("MUTES","DRUM LANES ONLY");
        }else if(lab_tab==LAB_STUDIO){
            TIP("SELECT KNOB","CHANGE BANK");
            TIP("KNOBS 1 TO 4","CHANGE VALUES");
            TIP("SETTINGS","WHOLE PROJECT");
        }else if(lab_tab==LAB_LIVE){
            TIP("METERS","LAYER LEVELS");
            TIP("PEAK","MASTER LIMITER");
        }else if(lab_tab==LAB_SYSTEM){
            TIP("OCT-","BACK TO GLOBAL");
            TIP("SELECT KNOB",system_details?"AUDIO TEST":"DEVICE DETAILS");
            TIP("SEL","RESET AUDIO METERS");
            if(!system_details && !project_mode && !safe_boot){
                TIP("KNOB 1 RIGHT","TEMPORARY STEPS");
                TIP("KNOB 1 LEFT","SAVED STEPS ONLY");
                TIP("KNOB 2 RIGHT","ENABLE PROJECT");
            }else{
                TIP("HEADROOM","FREE AUDIO TIME");
                TIP("LATE BLOCKS","MISSED DEADLINES");
            }
            TIP("GLO","GO BACK");
            break;
        }else{
            TIP("SELECT","CHOOSE STRIP METER");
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
    if(!gesture_active && creative_deck() && mix_page() && !vocal_typing && !mix_calibration)
        footer="DECK: LIST > SAMPLE > REC > K2";
    panel_hint(footer,PANEL_OFF);
}
