/* SPDX-License-Identifier: GPL-3.0-only */
#define MDMA_CREATIVE_UI_TEST 1
#define MDMA_LINK_TEST 1
#include <stdbool.h>
static bool link_test_usb;
static bool deck_link_usb_ready(void){return link_test_usb;}
#include <stdio.h>
#include <string.h>
static void bounds(int,int,int,int,const char *);
#define MDMA_TEXT_BOUNDS bounds
#define main previous_panel_suite
#include "test-panel.c"
#undef main


static unsigned errors, frames, used;
static int help;
static struct {int x,y,end,bottom; const char *text;} runs[150];
static char labels[150][45];
static void bounds(int x,int y,int width,int height,const char *text)
{
    assert(used<150);
    if(!help && page==PAGE_LAB && lab_tab==LAB_ENV && !tool_menu && x==8 && y<10)
        assert(!strcmp(text,"ENV"));
    if(!help && page==PAGE_MIX_TOOLS && x==8 && y<10)assert(!strcmp(text,"MIX.MENU"));
    if(!help && page==PAGE_ADVANCED && x==8 && y<10){
        if(!advanced_detail)assert(!strcmp(text,advanced_fx_menu?"TOOLS":"ADV"));
        assert(x+width<=138); /* Play/stop indicator begins at column 138. */
        if(advanced_detail && advanced_row==ADV_BT)assert(!strcmp(text,"BT"));
        if(advanced_detail && advanced_row==ADV_USB)assert(!strcmp(text,"USB"));
    }
    snprintf(labels[used],sizeof labels[used],"%s",text);
    runs[used]=(typeof(runs[0])){x,y,x+width,y+height,labels[used]};
    int outside=x<0 || x+width>240 || y<0 || y+height>240;
    for(unsigned i=0;i<=used;i++){
        typeof(runs[0]) a=runs[i];
        if(i==used?!outside:(a.end<=x || x+width<=a.x || a.bottom<=y || y+height<=a.y))continue;
        if(errors++<30)fprintf(stderr,"page=%u help=%d bank=%u tool=%u (%d %d) %s / %s\n",
                             page,help,knob_bank,lab_tab,x,y,text,i==used?"outside":a.text);
    }
    ++used;
}

static void review(void)
{
    panel_show();
    fm1_ms+=120;
    used=0;help=0;panel_render();assert(used);++frames;
    used=0;help=1;panel_help();assert(used);++frames;
}

static void tour(void)
{
    for(page=PAGE_HOME;page<=PAGE_ADVANCED;++page){
        if(page==PAGE_LAB){
            for(lab_tab=0;lab_tab<=LAB_SYSTEM;++lab_tab){
                for(unsigned i=0;i<(lab_tab==LAB_STUDIO?STUDIO_COUNT/4:1);i++){
                    studio_page=i;
                    system_details=false;
                    review();
                }
                if(lab_tab==LAB_SYSTEM){system_details=true;review();}
            }
            lab_tab=0;
        }else if(page==PAGE_GLO){
            for(global_row=0;global_row<GLO_COUNT;global_row++){
                review();
                if(global_row>=GLO_CREATE && global_row<=GLO_RESET){
                    global_confirmation=global_row+1;review();global_confirmation=0;
                }
            }
            global_row=0;
        }else if(page==PAGE_ADVANCED){
            for(unsigned menu=0;menu<2;menu++){
                advanced_fx_menu=menu;
                const uint8_t *rows=advanced_menu_rows();
                for(unsigned i=0;i<advanced_menu_count();i++){
                    advanced_row=rows[i];review();
                    advanced_detail=true;review();advanced_detail=false;
                }
            }
            advanced_fx_menu=false;
            advanced_row=ADV_WIFI;advanced_detail=true;
            net.state=NET_CONNECTED;net.ip=0xc0a8ffff;net.row=NET_WEB_ROW;
            review();
            net.screen=NET_LIST;net.row=NET_UDP_ROW;net.audio=1;review();
            memset(&net,0,sizeof net);
            advanced_detail=false;advanced_row=0;
        }else if(page==PAGE_SEQ){
            for(seq_layer=0;seq_layer<LAYER_COUNT;seq_layer++){
                review();
                if(seq_layer!=4){
                    held_seq_layer=seq_layer;
                    held_seq_step=0;
                    for(step_bank=0;step_bank<3;step_bank++)review();
                    held_seq_step=16;step_bank=0;
                }
            }
            seq_layer=0;
        }else if(page==PAGE_HOME || page==PAGE_STAGE || page==PAGE_MIX){
            for(knob_bank=0;knob_bank<BANK_COUNT;knob_bank++)review();
            knob_bank=0;
        }else review();
    }
    used=0;help=0;draw_bank_picker();++frames;
}

static void tap_key(unsigned key){press(key);release(key);}
static void session_detail(void)
{
    press(BTN_EDIT);press(BTN_FX);release(BTN_FX);release(BTN_EDIT);
}
static void choose_session_bank(unsigned bank)
{
    if(knob_bank==bank)return;
    press(BTN_FX);
    enc[ENC_SELECT]=(int)bank-(int)knob_bank;panel_scan_knobs();
    release(BTN_FX);
    assert(knob_bank==bank);
}

static void sample_layer(void)
{
    advanced_fx_menu=false;advanced_detail=true;page=PAGE_ADVANCED;advanced_row=ADV_WIFI;
    net.state=NET_CONNECTED;net.ip=0xc0000201u;net.screen=NET_LIST;net.row=NET_WEB_ROW;
    press(BTN_OCT_UP);
    assert(advanced_detail && advanced_row==ADV_RADIO && radio_back==RADIO_BACK_WIFI && net.screen==NET_LIST);
    press(BTN_OCT_DOWN);
    assert(advanced_detail && advanced_row==ADV_WIFI && net.row==NET_WEB_ROW && radio_back==RADIO_BACK_MENU);
    memset(&net,0,sizeof net);
    page=PAGE_HOME;advanced_detail=false;sample_focus=false;vocal_focus=false;
    creative_mock_ready=false;sample_capture_loop=false;
    panel_select_layer(layer_order[5]);
    enc[ENC_SELECT]=1;panel_scan_knobs();
    assert(vocal_list() && !sample_list() && LIST_COUNT==8 &&
           list_y(6)==154 && list_y(7)+17<panel_cards_baseline()-7);review();
    enc[ENC_SELECT]=1;panel_scan_knobs();
    assert(sample_list() && !creative_ready());review();
    unsigned before_mix=creative_get(CREATIVE_MIX);
    enc[ENC_KNOB1]=-3;panel_scan_knobs();assert(creative_get(CREATIVE_MIX)==before_mix);
    press(BTN_SEL);assert(advanced_detail && advanced_row==ADV_RADIO && radio_back==RADIO_BACK_LIST);
    press(BTN_OCT_UP);assert(advanced_detail && advanced_row==ADV_WIFI);
    press(BTN_OCT_DOWN);assert(advanced_detail && advanced_row==ADV_RADIO);
    press(BTN_OCT_DOWN);assert(page==PAGE_HOME && sample_list());
    press(BTN_SEL);assert(advanced_detail && advanced_row==ADV_RADIO && radio_back==RADIO_BACK_LIST);
    press(BTN_REC);assert(sample_editor() && sample_bank==SAMPLE_CAPTURE && radio_back==RADIO_BACK_LIST);
    press(BTN_OCT_DOWN);assert(advanced_detail && advanced_row==ADV_RADIO && radio_back==RADIO_BACK_LIST);
    press(BTN_OCT_DOWN);assert(page==PAGE_HOME && sample_list());
    press(BTN_REC);
    assert(sample_editor() && sample_bank==SAMPLE_CAPTURE);review();
    assert(!creative_input() && !creative_deck());
    enc[ENC_KNOB3]=1;panel_scan_knobs();assert(creative_input()==1);review();
    press(BTN_REC);assert(panel_event && strstr(panel_event,"BLUETOOTH"));review();
    enc[ENC_KNOB3]=17;panel_scan_knobs();assert(creative_input()==2);review();
    press(BTN_REC);assert(panel_event && strstr(panel_event,"USB"));review();
    creative_mock_state=CREATIVE_CAPTURE;
    enc[ENC_KNOB3]=-1;enc[ENC_KNOB4]=1;panel_scan_knobs();
    assert(creative_input()==2 && creative_deck()==1);review();
    enc[ENC_KNOB4]=50;panel_scan_knobs();assert(creative_deck()==51);review();
    enc[ENC_KNOB4]=70;panel_scan_knobs();assert(creative_deck()==101);review();
    press(BTN_HOME);assert(sample_list());
    const unsigned views[]={PAGE_HOME,PAGE_STAGE,PAGE_MIX};
    for(unsigned i=0;i<3;i++){
        page=views[i];stage_enabled=page==PAGE_STAGE;
        creative_mock_waiting=true;review();
        creative_mock_waiting=false;review();
    }
    session_detail();assert(sample_editor() && sample_bank==SAMPLE_CAPTURE);
    creative_mock_state=CREATIVE_LIVE;
    enc[ENC_KNOB3]=-20;enc[ENC_KNOB4]=-128;panel_scan_knobs();
    assert(!creative_input() && !creative_deck());review();
    enc[ENC_SELECT]=1;panel_scan_knobs();assert(sample_capture_loop);review();
    press(BTN_REC);assert(panel_event && sample_capture_loop);review();
    enc[ENC_SELECT]=1;panel_scan_knobs();assert(!sample_capture_loop);
    creative_mock_ready=true;
    press(BTN_REC);assert(clear_armed);
    enc[ENC_KNOB3]=1;panel_scan_knobs();assert(!clear_armed && creative_input()==1);
    enc[ENC_KNOB3]=-1;panel_scan_knobs();
    unsigned style_before=sample_chop_fx;
    unsigned gate=sample_pattern.mode;
    enc[ENC_ALGORITHM]=1;panel_scan_knobs();
    assert(sample_pattern.mode==gate && sample_bank==SAMPLE_CAPTURE);
    assert(!sample_capture_loop && sample_chop_fx==(style_before+1)%3);
    enc[ENC_SELECT]=1;panel_scan_knobs();assert(sample_capture_loop);
    unsigned loop_before=sample_loop_tone;
    enc[ENC_ALGORITHM]=-1;panel_scan_knobs();
    assert(sample_capture_loop && sample_loop_tone==(loop_before+2)%3);
    creative_mock_bar=true;
    press(BTN_EDIT);assert(sample_bank==SAMPLE_TRIM);review();
    enc[ENC_ALGORITHM]=1;panel_scan_knobs();
    assert(sample_pattern.mode==gate && !sample_capture_loop);
    for(int pass=0;pass<2;pass++){
        press(BTN_FX);release(BTN_FX);
        assert(advanced_detail && advanced_row==ADV_FX && router_extra==1);
        int old=router_value(ADV_FX,0);
        enc[ENC_KNOB1]=old? -1:1;panel_scan_knobs();
        assert(router_value(ADV_FX,0)!=old);
        enc[ENC_KNOB1]=old?1:-1;panel_scan_knobs();
        press(pass?BTN_FX:BTN_OCT_DOWN);
        if(pass)release(BTN_FX);
        assert(sample_editor() && sample_bank==SAMPLE_TRIM);
    }
    unsigned tone=creative_get(CREATIVE_TONE);
    enc[ENC_KNOB1+1]=-4;panel_scan_knobs();
    assert(creative_get(CREATIVE_TONE)==tone-4);
    unsigned vl=post_controls[POST_VOCAL].eq[0],vh=post_controls[POST_VOCAL].eq[3];
    enc[ENC_KNOB1+2]=-2;enc[ENC_KNOB1+3]=3;panel_scan_knobs();
    assert(post_controls[POST_SAMPLE].eq[0]==EQ_FLAT-2 && post_controls[POST_SAMPLE].eq[3]==EQ_FLAT+3 &&
           post_controls[POST_VOCAL].eq[0]==vl && post_controls[POST_VOCAL].eq[3]==vh);
    enc[ENC_KNOB1+2]=2;enc[ENC_KNOB1+3]=-3;panel_scan_knobs();
    press(BTN_SEQ);assert(sample_bank==SAMPLE_STEPS);review();
    creative_mock_bar=false;
    press(BTN_HOME);panel_select_layer(layer_order[5]);
    enc[ENC_SELECT]=2;panel_scan_knobs();
    assert(sample_list() && LIST_COUNT==8);
    for(unsigned mode=SAMPLE_FREE;mode<=SAMPLE_USER;mode++){
        sample_pattern.mode=mode;review();
    }
    sample_pattern.mode=SAMPLE_FREE;
    press(BTN_SEQ);assert(sample_editor() && sample_bank==SAMPLE_STEPS);
    press(BTN_HOME);assert(sample_list());
    session_detail();assert(sample_editor() && sample_bank==SAMPLE_TRIM);review();
    press(BTN_EDIT);assert(sample_bank==SAMPLE_SOUND);review();
    press(BTN_SEQ);assert(sample_bank==SAMPLE_STEPS);review();
    assert(sample_pattern.mode==SAMPLE_FREE && !sample_pattern.hits);
    for(unsigned mode=SAMPLE_FREE;mode<=SAMPLE_DERIVE;mode++){
        unsigned old_step=sample_step;
        press(BTN_OCT_UP);
        assert(panel_key(sample_keys[4]));
        enc[ENC_SELECT]=3;enc[ENC_KNOB1]=1;enc[ENC_KNOB1+1]=3;panel_scan_knobs();
        assert(sample_pattern.mode==mode && !sample_pattern.hits && sample_step==old_step);
        assert(!sample_pattern.slice[old_step]);review();
        if(mode==SAMPLE_FREE){enc[ENC_ALGORITHM]=1;panel_scan_knobs();}
    }
    enc[ENC_KNOB1+3]=1;panel_scan_knobs();assert(sample_pattern.variation==1);
    sample_pattern.derived=0x5555;
    assert(sample_mask()==0); /* No grid or step LEDs in DERIVE. */
    enc[ENC_ALGORITHM]=1;panel_scan_knobs();assert(sample_pattern.mode==SAMPLE_USER);
    for(unsigned j=0;j<16;j++){
        assert(panel_key(sample_keys[j]));
        assert(sample_pattern.mode==SAMPLE_USER && sample_step==j);
        assert(sample_pattern.hits==(1u<<(j+1))-1);
    }
    enc[ENC_KNOB1]=-1;panel_scan_knobs();assert(sample_pattern.hits==32767);
    enc[ENC_KNOB1]=2;panel_scan_knobs();assert(sample_pattern.hits==65535);
    enc[ENC_KNOB1+1]=3;enc[ENC_KNOB1+2]=-2;enc[ENC_KNOB1+3]=-1;panel_scan_knobs();
    assert(sample_pattern.slice[15]==3 && sample_pattern.pitch[15]==10 && sample_pattern.level[15]==126);
    review();press(BTN_OCT_UP);assert(sample_pattern.hits==32767);
    press(BTN_HOME);assert(sample_list());
    enc[ENC_SELECT]=-1;panel_scan_knobs();
    assert(vocal_list() && !sample_focus);review();
    session_detail();assert(vocal_typing);review();
    press(BTN_REC);assert(!vocal_len);press(BTN_SEL);assert(vocal_typing);review();
    press(BTN_OCT_UP);assert(vocal_len==1 && *vocal_draft=='A');
    enc[ENC_SELECT]=1;panel_scan_knobs();
    press(BTN_OCT_UP);press(BTN_ENV);press(BTN_OCT_UP);press(BTN_SEL);
    assert(!vocal_typing && !strcmp(vocal_text,"AB") && (vocal_command&3)==SAY_TEXT);
    session_detail();press(BTN_REC);press(BTN_OCT_DOWN);assert(!strcmp(vocal_text,"AB"));
    unsigned pitch=vocal_control[0];
    knob_bank=BANK_MIX;choose_session_bank(BANK_SOUND);assert(knob_bank==BANK_SOUND);
    enc[ENC_KNOB1]=1;panel_scan_knobs();assert(vocal_control[0]==pitch+1);
    choose_session_bank(BANK_MIX);assert(knob_bank==BANK_MIX);
    vocal_mode=VOCAL_ONCE;vocal_steps=VOCAL_DEFAULT_STEPS;
    press(BTN_SEQ);assert(page==PAGE_VOCAL_SEQ);review();
    press(BTN_OCT_UP);assert(vocal_steps==VOCAL_DEFAULT_STEPS);
    enc[ENC_ALGORITHM]=2;panel_scan_knobs();assert(vocal_mode==VOCAL_BEAT && !vocal_beat_on);review();
    press(BTN_SEL);assert(vocal_beat_on);
    press(BTN_SEL);assert(!vocal_beat_on && (vocal_command&3)==SAY_STOP);
    enc[ENC_SELECT]=1;panel_scan_knobs();press(BTN_OCT_UP);
    assert(vocal_steps==(VOCAL_DEFAULT_STEPS|2));
    assert(panel_key(sample_keys[1]) && vocal_steps==VOCAL_DEFAULT_STEPS);
    enc[ENC_ALGORITHM]=1;panel_scan_knobs();assert(vocal_mode==VOCAL_ONCE);
    press(BTN_SEQ);release(BTN_SEQ);assert(vocal_list());
    assert(panel_key(16) && ((vocal_command>>2)&31)==16);
    enc[ENC_SELECT]=2;panel_scan_knobs();
    assert(!vocal_focus && !sample_focus && selected_layer==layer_order[0]);
    sample_pattern=(SamplePattern)SAMPLE_DEFAULTS;
    advanced_row=0;
}

static void classic_header(void)
{
    const char *badges[]={"BPM","SAFE","LOCK","WAIT","USB","TRS"};
    panel_skin=SKIN_CLASSIC;
    for(unsigned i=0;i<6;i++){
        page=i==2?PAGE_SAVE:PAGE_HOME;
        groove_save_ready=i!=2;
        safe_boot=i==1;
        qa_source=i==5?2:i>=3;
        qa_running=i>=4;
        help=used=0;
        cv_begin(240,38,PANEL_BG);
        panel_header("INTRO",C_WHITE);
        unsigned found=0;
        for(unsigned j=0;j<used;j++){
            if(strcmp(runs[j].text,badges[i]))continue;
            assert(runs[j].x>=157 && runs[j].end<=189);
            assert(runs[j].y>=6 && runs[j].bottom<=15);
            ++found;
        }
        assert(found==1);
        for(int x=148;x<189;x++){
            assert(cv_px[5*240+x]==PANEL_BG);
            assert(cv_px[20*240+x]==PANEL_BG);
        }
    }
    qa_running=qa_source=0;
}

static void city_sessions(void)
{
    groove_enabled=qa_running=0;
    queued_city=CITY_COUNT;
    page=PAGE_HOME;advanced_detail=false;
    vocal_focus=true;sample_focus=false;
    city_select(0,false);
    panel_reset_city(0);panel_reset_city(2);
    const uint8_t neutral[]=SESSION_MOD_DEFAULTS;
    for(unsigned l=0;l<POST_COUNT;l++)
        for(unsigned i=0;i<SESSION_MOD_BYTES;i++)session_mod[l][i]=SESSION_MOD_BYTES*l+i+1;
    session_detail();press(BTN_REC);press(BTN_OCT_UP);
    assert(vocal_typing && !strcmp(vocal_draft,"A"));
    enc[ENC_ALGORITHM]=1;panel_scan_knobs();
    assert(!active_city && !strcmp(vocal_draft,"A"));
    enc[ENC_PRESETS]=1;panel_scan_knobs();
    assert(active_city==2 && vocal_typing && !strcmp(vocal_draft,VOCAL_DEFAULT_TEXT));
    for(unsigned l=0;l<POST_COUNT;l++)
        for(unsigned i=0;i<SESSION_MOD_BYTES;i++)assert(session_mod[l][i]==neutral[i]);
    press(BTN_REC);enc[ENC_SELECT]=1;panel_scan_knobs();press(BTN_OCT_UP);
    enc[ENC_PRESETS]=-1;panel_scan_knobs();
    assert(!active_city && !strcmp(vocal_draft,"A") && !vocal_pick);
    for(unsigned l=0;l<POST_COUNT;l++)
        for(unsigned i=0;i<SESSION_MOD_BYTES;i++)assert(session_mod[l][i]==SESSION_MOD_BYTES*l+i+1);
    press(BTN_SEL);press(BTN_SEQ);
    enc[ENC_ALGORITHM]=1;panel_scan_knobs();
    for(unsigned k=0;k<4;k++)enc[ENC_KNOB1+k]=1;
    panel_scan_knobs();
    enc[ENC_ALGORITHM]=1;panel_scan_knobs();
    assert(!active_city && vocal_mode==VOCAL_BEAT);
    enc[ENC_ALGORITHM]=-1;panel_scan_knobs();
    assert(!active_city && vocal_mode==VOCAL_LOOP);
    enc[ENC_PRESETS]=1;panel_scan_knobs();
    assert(active_city==2 && vocal_mode==VOCAL_ONCE && vocal_control[0]==60);
    press(BTN_SEQ);release(BTN_SEQ);assert(vocal_list());
    session_detail();
    assert(!strcmp(vocal_draft,"B") && vocal_pick==1);
    press(BTN_SEL);
    assert(!strcmp(vocal_text,"B"));
    session_detail();press(BTN_REC);press(BTN_OCT_DOWN);
    session_detail();assert(!strcmp(vocal_draft,"B"));press(BTN_OCT_DOWN);
    groove_enabled=3;
    enc[ENC_PRESETS]=-1;panel_scan_knobs();
    assert(active_city==2 && queued_city==0 && !strcmp(vocal_text,"B"));
    ++city_switch_serial;panel_city_poll();groove_enabled=0;
    assert(!active_city && !strcmp(vocal_text,"A") && vocal_mode==VOCAL_LOOP);
    assert(vocal_control[0]==61 && vocal_control[1]==65 && vocal_control[2]==69 && vocal_control[3]==81);
    vocal_focus=false;sample_focus=true;
    creative_set(0,42);
    sample_playback=SAMPLE_BEAT;sample_beat_mode=SAMPLE_USER;
    sample_pattern.mode=SAMPLE_USER;sample_pattern.hits=5;sample_pattern.pitch[2]=20;
    enc[ENC_ALGORITHM]=1;panel_scan_knobs();
    assert(!active_city && sample_playback==SAMPLE_PUNCH && sample_pattern.mode==SAMPLE_FREE && sample_pattern.hits==5);
    enc[ENC_ALGORITHM]=-1;panel_scan_knobs();
    assert(!active_city && sample_playback==SAMPLE_BEAT && sample_pattern.mode==SAMPLE_USER);
    enc[ENC_SELECT]=-1;panel_scan_knobs();assert(!active_city && vocal_list());
    enc[ENC_SELECT]=1;panel_scan_knobs();assert(!active_city && sample_list());
    enc[ENC_PRESETS]=1;panel_scan_knobs();
    assert(active_city==2 && sample_list() && !sample_pattern.hits && creative_get(0)==127);
    session_detail();assert(sample_editor());
    creative_set(0,35);
    enc[ENC_PRESETS]=-1;panel_scan_knobs();
    assert(!active_city && sample_editor() && sample_pattern.hits==5 && creative_get(0)==42);
    assert(sample_pattern.pitch[2]==20 && sample_pattern.mode==SAMPLE_USER);
    press(BTN_SEQ);assert(sample_bank==SAMPLE_STEPS);
    enc[ENC_ALGORITHM]=-1;panel_scan_knobs();
    assert(!active_city && sample_pattern.mode==SAMPLE_DERIVE && sample_editor());
    enc[ENC_ALGORITHM]=1;panel_scan_knobs();
    assert(!active_city && sample_pattern.mode==SAMPLE_USER);
    enc[ENC_PRESETS]=1;panel_scan_knobs();
    assert(active_city==2 && creative_get(0)==35 && !sample_pattern.hits);
    advanced_row=ADV_EQ;advanced_detail=true;router_extra=1;
    for(unsigned m=0;m<4;m++){
        const unsigned menus[]={ADV_MIXER,ADV_EQ,ADV_FX,ADV_VISUAL};
        advanced_row=menus[m];
        panel_select_layer(layer_order[5]);
        enc[ENC_SELECT]=1;panel_scan_knobs();assert(router_layer()==LAYER_COUNT+POST_VOCAL);
        enc[ENC_SELECT]=1;panel_scan_knobs();assert(router_layer()==LAYER_COUNT+POST_SAMPLE);
        enc[ENC_SELECT]=1;panel_scan_knobs();assert(router_layer()==layer_order[0]);
        enc[ENC_SELECT]=-1;panel_scan_knobs();assert(router_layer()==LAYER_COUNT+POST_SAMPLE);
    }
    const unsigned strips[]={ADV_MIXER,ADV_FX,ADV_EQ};
    const unsigned sample_mode=sample_pattern.mode,voice_mode=vocal_mode;
    const unsigned playback=sample_playback,voice_cmd=vocal_command;
    for(unsigned strip=0;strip<3;strip++){
        advanced_row=strips[strip];
        panel_select_layer(list_layer(0));
        for(unsigned row=0;row<LIST_COUNT;row++){
            assert(router_layer()==list_layer(row));
            panel_show();fm1_ms+=120;used=0;help=0;panel_render();++frames;
            enc[ENC_ALGORITHM]=1;panel_scan_knobs();
            assert(active_city==2 && queued_city==CITY_COUNT && vocal_mode==voice_mode &&
                   sample_pattern.mode==sample_mode && sample_playback==playback &&
                   vocal_command==voice_cmd);
        }
        assert(router_layer()==list_layer(0));
        enc[ENC_ALGORITHM]=-1;panel_scan_knobs();
        assert(router_layer()==LAYER_COUNT+POST_SAMPLE);
        enc[ENC_ALGORITHM]=-1;panel_scan_knobs();
        assert(router_layer()==LAYER_COUNT+POST_VOCAL);
    }
    advanced_row=ADV_VISUAL;
    for(unsigned extra=1;extra<=2;extra++){
        router_extra=extra;enc[ENC_ALGORITHM]=1;panel_scan_knobs();
        assert(active_city==2 && queued_city==CITY_COUNT &&
               vocal_mode==voice_mode && sample_pattern.mode==sample_mode);
    }
    router_extra=0;
    press(BTN_HOME);sample_focus=false;
    creative_mock_ready=true;
    creative_mock_state=CREATIVE_LOOP;
    vocal_steps=3;sample_pattern.hits=7;
    reset_all_cities=false;
    panel_factory_reset();
    assert(active_city==2 && !strcmp(vocal_text,VOCAL_DEFAULT_TEXT) &&
           creative_get(0)==127 && !creative_ready() && creative_state()==CREATIVE_LIVE);
    assert(vocal_steps==VOCAL_DEFAULT_STEPS && !sample_pattern.hits && (vocal_command&3)==SAY_STOP);
    panel_create_city();assert(active_city==3);
    panel_create_city();assert(active_city==4);
    strcpy(vocal_text,"FOUR");creative_set(0,54);
    city_select(3,false);panel_delete_city();
    assert(city_count==4 && !active_city && !strcmp(vocal_text,"A"));
    city_select(3,false);assert(!strcmp(vocal_text,"FOUR") && creative_get(0)==54);
    panel_create_city();assert(active_city==4 && !strcmp(vocal_text,VOCAL_DEFAULT_TEXT));
    creative_mock_ready=true;creative_mock_state=CREATIVE_LOOP;
    reset_all_cities=true;panel_factory_reset();reset_all_cities=false;
    assert(!active_city && city_count==FACTORY_COUNT && !strcmp(vocal_text,VOCAL_DEFAULT_TEXT));
    assert(!creative_ready() && creative_state()==CREATIVE_LIVE && vocal_steps==VOCAL_DEFAULT_STEPS);
    /* Fill every city slot, keep distinct Sample settings and voice data,
     * and reject a ninth city without touching the active one. */
    while(city_count<CITY_COUNT)panel_create_city();
    assert(city_count==8 && active_city==7);
    for(unsigned i=0;i<CITY_COUNT;i++){
        city_select(i,false);
        strcpy(vocal_text,"CITY A");
        vocal_text[5]=(char)('A'+i);
        vocal_steps=1u<<i;
        sample_pattern.hits=256u+i;
        creative_set(CREATIVE_MIX,100+i);
    }
    global_row=GLO_CREATE;page=PAGE_GLO;global_confirmation=0;
    press(BTN_OCT_UP);
    assert(global_confirmation==GLO_DIALOG_LIMIT && city_count==8 && active_city==7);
    press(BTN_OCT_DOWN);
    for(unsigned i=0;i<CITY_COUNT;i++){
        city_select(i,false);
        assert(vocal_text[5]=='A'+i && vocal_steps==(1u<<i));
        assert(sample_pattern.hits==256u+i && creative_get(CREATIVE_MIX)==100+i);
    }
    creative_mock_ready=true;creative_mock_state=CREATIVE_LOOP;
    panel_factory_reset();
    assert(city_count==8 && active_city==7 && !creative_ready() &&
           !strcmp(vocal_text,VOCAL_DEFAULT_TEXT) && vocal_steps==VOCAL_DEFAULT_STEPS);
    for(unsigned i=0;i+1<CITY_COUNT;i++){
        city_select(i,false);
        assert(vocal_text[5]=='A'+i && vocal_steps==(1u<<i));
        assert(sample_pattern.hits==256u+i && creative_get(CREATIVE_MIX)==100+i);
    }
    unsigned wallpaper_before=wallpaper_style,saver_before=saver_style,skin_before=panel_skin;
    wallpaper_style=WALL_CUSTOM;saver_style=SAVER_LOGO;panel_skin=SKIN_FRACTAL;
    reset_all_cities=true;panel_factory_reset();reset_all_cities=false;
    assert(city_count==FACTORY_COUNT && !active_city && wallpaper_style==WALL_CUSTOM &&
           saver_style==SAVER_LOGO && panel_skin==SKIN_FRACTAL);
    wallpaper_style=wallpaper_before;saver_style=saver_before;panel_skin=skin_before;
    creative_mock_ready=true; /* The following navigation tests use a captured clip. */
}

static void all_city_reset_factory_skin(void)
{
    uint8_t expected[GROOVE_RECORD], actual[GROOVE_RECORD];
    const GlobalPreferences before=preferences_current();
    const unsigned saved_wall=wallpaper_style, saved_saver=saver_style;
    panel_skin=SKIN_CLASSIC;
    wallpaper_style=WALL_CUSTOM;
    saver_style=SAVER_LOGO;
    const int expected_display=display_options();
    GlobalPreferences classic=preferences_current();
    preferences_restore(&classic,expected_display);
    active_city=0;city_count=FACTORY_COUNT;
    for(unsigned i=0;i<FACTORY_COUNT;i++)panel_reset_city(i);
    groove_encode(expected);
    for(unsigned i=0;i<FACTORY_COUNT;i++) {
        groove_edits[i].bpm=90+i;
        panel_mix[i][1][MIX_VOL]=36+i;
        layer_variation[i][1]=1+i;
        layer_origin[i][1]=(i+1)%FACTORY_COUNT;
    }
    panel_create_city();
    assert(city_count==FACTORY_COUNT+1 && active_city==FACTORY_COUNT);
    page=PAGE_GLO;global_row=GLO_RESET;global_confirmation=0;
    const unsigned erase_before=erases;
    reset_all_cities=true;
    panel_global_press(1);
    assert(global_confirmation && panel_skin==SKIN_CLASSIC);
    panel_global_press(-1);
    assert(!global_confirmation && city_count==FACTORY_COUNT+1 && panel_skin==SKIN_CLASSIC);
    assert(groove_edits[0].bpm==90 && erases==erase_before);
    panel_global_press(1);
    panel_global_press(1);
    assert(!global_confirmation && page==PAGE_HOME);
    assert(panel_skin==SKIN_FRACTAL && city_count==FACTORY_COUNT && !active_city);
    assert(display_options()==expected_display && erases==erase_before);
    groove_encode(actual);
    assert(!memcmp(actual+8,expected+8,FACTORY_COUNT*GROOVE_CITY_BYTES));
    GlobalPreferences stored=preferences_current();
    assert(stored.skin==SKIN_FRACTAL);
    assert(!preferences_dirty(fm1_ms) && preferences_pending);
    assert(preferences_dirty(fm1_ms+1000u));
    stored.skin=before.skin;
    assert(!memcmp(&stored,&before,sizeof stored));
    stored.skin=SKIN_FRACTAL;
    panel_skin=SKIN_PRISMA;
    preferences_restore(&stored,expected_display);
    assert(panel_skin==SKIN_FRACTAL);

    /* Restoring one city does not impose the new skin. */
    panel_skin=SKIN_CLASSIC;
    reset_all_cities=false;
    panel_factory_reset();
    assert(panel_skin==SKIN_CLASSIC);
    wallpaper_style=saved_wall;saver_style=saved_saver;
    panel_skin=before.skin;
}

static void switching(void)
{
    page=PAGE_GLO;
    global_row=GLO_ADVANCED;
    queued_city=CITY_COUNT;
    groove_enabled=groove_sounding=0;
    project_mode=live_expand=true;
    groove_autosave_boot();
    for(global_row=GLO_MIDI;global_row<=GLO_ADVANCED;global_row++){
        unsigned old=active_city;
        enc[ENC_ALGORITHM]=1;panel_scan_knobs();assert(active_city==old && queued_city==CITY_COUNT);
        enc[ENC_PRESETS]=1;panel_scan_knobs();assert(active_city==city_turn(old,1));
        enc[ENC_PRESETS]=-1;panel_scan_knobs();assert(active_city==old);
    }
    global_row=GLO_ADVANCED;
    press(BTN_SEL);assert(page==PAGE_GLO);
    advanced_selected[false]=ADV_BT;
    advanced_selected[true]=ADV_CITY_TEMPO;
    press(BTN_OCT_UP);
    assert(page==PAGE_ADVANCED && !advanced_fx_menu && panel_global_heading());
    groove_enabled=3;
    for(unsigned menu=0;menu<2;menu++){
      const uint8_t *rows=advanced_menu_rows();
      for(unsigned row=0;row<advanced_menu_count();row++){
        const unsigned i=rows[row];
        assert(advanced_row==i);
        enc[ENC_ALGORITHM]=1;panel_scan_knobs();assert(queued_city==CITY_COUNT);
        enc[ENC_PRESETS]=1;panel_scan_knobs();assert(queued_city==city_turn(active_city,1));
        enc[ENC_PRESETS]=-1;panel_scan_knobs();assert(queued_city==CITY_COUNT && advanced_row==i);
        press(BTN_SEL);assert(!advanced_detail && panel_event && strstr(panel_event,"OCT+ OPEN"));
        press(BTN_OCT_UP);
        if(i==ADV_FACTORY){
            assert(advanced_detail && panel_modal());review();
            press(BTN_OCT_UP);assert(advanced_detail);
            press(BTN_OCT_DOWN);assert(!advanced_detail);
            enc[ENC_SELECT]=1;panel_scan_knobs();continue;
        }
        if(i==ADV_CITY_SOUND){
            assert(advanced_detail && !panel_global_heading());
            unsigned city=active_city,other=city_turn(city,1);
            unsigned b=city_bass_alien[city],l=city_lead_alien[city];
            unsigned ob=city_bass_alien[other],ol=city_lead_alien[other];
            city_sound_row=SOUND_BASS;
            enc[ENC_ALGORITHM]=1;panel_scan_knobs();assert(city_bass_alien[city]==(b^1u));
            enc[ENC_SELECT]=1;enc[ENC_ALGORITHM]=1;panel_scan_knobs();
            assert(city_lead_alien[city]==(l^1u) && city_bass_alien[other]==ob && city_lead_alien[other]==ol);
            enc[ENC_KNOB1]=1;enc[ENC_KNOB2]=1;panel_scan_knobs();
            assert(city_bass_alien[city]==b && city_lead_alien[city]==l);
            enc[ENC_SELECT]=1;panel_scan_knobs();review();
            press(BTN_OCT_UP);assert(page==PAGE_EDIT && detail_return==PAGE_ADVANCED);
            press(BTN_EDIT);release(BTN_EDIT);
            assert(page==PAGE_ADVANCED && advanced_detail && advanced_fx_menu);
            press(BTN_OCT_DOWN);assert(!advanced_detail);
            enc[ENC_SELECT]=1;panel_scan_knobs();
            continue;
        }
        if(i==ADV_CITY_TEMPO){
            const unsigned other=city_turn(active_city,1);
            const unsigned other_bpm=groove_edits[other].bpm;
            const unsigned bpm=groove_edits[active_city].bpm;
            const unsigned release_mode=tempo_manual[active_city], swing=city_swing[active_city];
            const unsigned other_release=tempo_manual[other], other_swing=city_swing[other];
            enc[ENC_KNOB1]=1;panel_scan_knobs();
            assert(groove_edits[active_city].bpm==bpm && tempo_manual[active_city]!=release_mode);
            enc[ENC_KNOB1]=-1;panel_scan_knobs();
            assert(!panel_global_heading());
            enc[ENC_KNOB1]=1;enc[ENC_KNOB2]=1;enc[ENC_KNOB3]=1;panel_scan_knobs();
            assert(groove_edits[active_city].bpm==bpm+1 && groove_edits[other].bpm==other_bpm);
            assert(tempo_manual[active_city]!=release_mode && city_swing[active_city]==swing+1);
            assert(tempo_manual[other]==other_release && city_swing[other]==other_swing);
            assert((harmonic_controls>>8)==swing+1);
            enc[ENC_KNOB1]=-1;enc[ENC_KNOB2]=-1;enc[ENC_KNOB3]=-1;panel_scan_knobs();
            assert(tempo_manual[active_city]==release_mode && city_swing[active_city]==swing);
            review();press(BTN_OCT_DOWN);
            assert(!advanced_detail);
            enc[ENC_SELECT]=1;panel_scan_knobs();
            continue;
        }
        {
            unsigned mode=sample_pattern.mode;
            enc[ENC_ALGORITHM]=1;panel_scan_knobs();
            if(i==ADV_SAMPLER){
                assert(queued_city==CITY_COUNT && sample_pattern.mode==mode);
                enc[ENC_ALGORITHM]=-1;panel_scan_knobs();
                assert(sample_pattern.mode==mode);
            }
            assert(queued_city==CITY_COUNT);
            const unsigned layer=router_layer();
            enc[ENC_PRESETS]=1;panel_scan_knobs();
            assert(queued_city==city_turn(active_city,1) && router_layer()==layer);
            enc[ENC_PRESETS]=-1;panel_scan_knobs();
            assert(queued_city==CITY_COUNT);
        }
        if(i==ADV_BT){
            assert(bt_role==BT_RECEIVE);
            enc[ENC_SELECT]=1;panel_scan_knobs();assert(bt_role==BT_MIDI);review();
            enc[ENC_SELECT]=1;panel_scan_knobs();assert(bt_role==BT_HEADPHONES);review();
            enc[ENC_SELECT]=1;panel_scan_knobs();assert(bt_role==BT_RECEIVE);
        }
        if(i==ADV_MONITOR){
            for(unsigned port=0;port<3;port++){
                for(unsigned view=0;view<MON_END;view++){
                    assert(monitor_view==view && monitor_port==port);review();
                    enc[ENC_SELECT]=1;panel_scan_knobs();
                }
                press(BTN_ENV);enc[ENC_KNOB1]=1;panel_scan_knobs();
            }
        }
        if(i==ADV_BATTERY){
            assert(battery_estimate(0)<0 && battery_estimate(501)==0 &&
                   battery_estimate(531)==25 && battery_estimate(561)==50 &&
                   battery_estimate(591)==75 && battery_estimate(621)==100);
            assert(battery_decode(0,1,0,0)==BAT_CELL && battery_decode(32,1,0,0)==BAT_CHARGING &&
                   battery_decode(32,1,1,1)==BAT_FULL && battery_decode(32,0,0,0)==BAT_USB);
            assert(battery_decode(0,0,0,1)==BAT_USB && battery_decode(0,0,0,0)==BAT_CELL &&
                   battery_decode(255,255,255,0)==BAT_UNKNOWN && battery_decode(255,255,255,1)==BAT_USB);
            const unsigned layer=selected_layer;
            enc[ENC_SELECT]=1;panel_scan_knobs();assert(selected_layer==layer);
            battery_percent=100;battery_supply=BAT_CHARGING;review();
            battery_percent=-1;battery_supply=BAT_USB;review();
            battery_supply=BAT_UNKNOWN;
        }
        if(i==ADV_SAMPLER){
            assert(sample_bank==SAMPLE_TRIM);
            press(BTN_ENV);assert(clear_armed);review();
            press(BTN_OCT_DOWN);assert(!clear_armed && advanced_detail);
            press(BTN_EDIT);unsigned level=creative_get(CREATIVE_MIX);
            enc[ENC_KNOB1]=-1;panel_scan_knobs();assert(creative_get(CREATIVE_MIX)==level-1);
            press(BTN_REC);assert(sample_bank==SAMPLE_CAPTURE);review();
            press(BTN_REC);assert(clear_armed);
            press(BTN_OCT_DOWN);assert(!clear_armed && advanced_detail);
        }
        if(i==ADV_SCENES){
            enc[ENC_SELECT]=1;panel_scan_knobs();press(BTN_SEL);assert(flow_mode==FLOW_OFF);
            press(BTN_OCT_UP);assert(flow_mode==FLOW_WALK);review();
            enc[ENC_KNOB1]=-30;panel_scan_knobs();assert(flow_controls[0]==1);
            enc[ENC_SELECT]=-1;panel_scan_knobs();press(BTN_OCT_UP);assert(flow_mode==FLOW_OFF);
        }
        if(i==ADV_USB){
            enc[ENC_KNOB1+1]=1;panel_scan_knobs();assert(capture_source==CAP_SYNTH);
            enc[ENC_KNOB1+1]=-1;panel_scan_knobs();assert(capture_source==CAP_MIX);
        }
        if(i==ADV_WIFI){
            enc[ENC_SELECT]=1;panel_scan_knobs();press(BTN_OCT_UP);
            assert(net.screen==NET_NAME);press(BTN_OCT_UP);assert(net.input[0]=='a');
            for(unsigned k=0;k<=NET_DEL;k++){
                assert(net.key==k);
                review();
                enc[ENC_SELECT]=1;panel_scan_knobs();
            }
            press(BTN_OCT_DOWN);assert(net.screen==NET_LIST && !net.input[0]);
        }
        if(i==ADV_MIDI){
            assert(page==PAGE_MIDI);
            for(unsigned k=0;k<64;k++){
                enc[ENC_SELECT]=1;panel_scan_knobs();review();
            }
            press(BTN_OCT_UP);assert(learn_armed);
            press(BTN_GLO);fm1_ms+=HELP_HOLD_MS+1;
            used=0;help=1;panel_render();assert(help_visible && learn_armed);
            help=0;release(BTN_GLO);
            assert(learn_armed && page==PAGE_MIDI);
            enc[ENC_ALGORITHM]=1;panel_scan_knobs();assert(learn_armed && queued_city==CITY_COUNT);
            enc[ENC_PRESETS]=1;panel_scan_knobs();assert(learn_armed && queued_city<CITY_COUNT);
            enc[ENC_PRESETS]=-1;panel_scan_knobs();assert(learn_armed && queued_city==CITY_COUNT);
            press(BTN_OCT_DOWN);assert(!learn_armed && page==PAGE_MIDI);
        }else assert(advanced_detail);
        press(BTN_OCT_DOWN);
        assert(!advanced_detail && page==PAGE_ADVANCED && advanced_row==i);
        assert(groove_enabled==3);
        enc[ENC_SELECT]=1;panel_scan_knobs();
      }
      press(BTN_OCT_DOWN);
      if(!menu){
          assert(page==PAGE_GLO && global_row==GLO_ADVANCED);
          press(BTN_HOME);assert(page==PAGE_HOME);
          unsigned bank=knob_bank;
          press(BTN_FX);release(BTN_FX);
          fm1_ms+=80;
          press(BTN_FX);release(BTN_FX);
          assert(page==PAGE_ADVANCED && advanced_fx_menu && !advanced_detail && knob_bank==bank);
          assert(!panel_global_heading());
      }
    }
    assert(page==PAGE_HOME && !advanced_detail);
    assert(!strcmp(bank_names[BANK_ENV],"ENV"));
}

static void glo_shortcut(void)
{
    page=PAGE_HOME;global_confirmation=0;
    fm1_ms=UINT32_MAX-100;
    press(BTN_GLO);release(BTN_GLO);
    assert(page==PAGE_GLO);
    fm1_ms+=170;press(BTN_GLO);fm1_ms+=100;release(BTN_GLO);
    assert(page==PAGE_ADVANCED && !advanced_detail && global_row==GLO_ADVANCED);
    press(BTN_GLO);release(BTN_GLO);assert(page==PAGE_GLO);
    press(BTN_GLO);release(BTN_GLO);assert(page==PAGE_HOME);
    fm1_ms+=170;press(BTN_GLO);release(BTN_GLO);assert(page==PAGE_ADVANCED);
    press(BTN_OCT_DOWN);assert(page==PAGE_GLO);
    press(BTN_GLO);release(BTN_GLO);assert(page==PAGE_HOME);

    fm1_ms+=GLO_DOUBLE_MS+1;
    press(BTN_GLO);release(BTN_GLO);assert(page==PAGE_GLO);
    fm1_ms+=GLO_DOUBLE_MS+1;press(BTN_GLO);release(BTN_GLO);assert(page==PAGE_HOME);
    fm1_ms+=GLO_DOUBLE_MS+1;
    press(BTN_GLO);release(BTN_GLO);enc[ENC_SELECT]=1;panel_scan_knobs();
    press(BTN_GLO);release(BTN_GLO);assert(page==PAGE_HOME);
    fm1_ms+=GLO_DOUBLE_MS+1;
    press(BTN_GLO);release(BTN_GLO);press(BTN_GLO);fm1_ms+=HELP_HOLD_MS;
    used=0;help=1;panel_render();++frames;assert(help_visible);release(BTN_GLO);assert(page==PAGE_GLO);
    press(BTN_GLO);release(BTN_GLO);assert(page==PAGE_HOME);
}

static void wireless_shortcuts(void)
{
    const uint32_t glo=1u<<BTN_GLO;
    const unsigned keys[]={BTN_HOME,BTN_FX,BTN_SEL};
    const unsigned rows[]={ADV_RADIO,ADV_WIFI,ADV_BT};
    for(unsigned i=0;i<3;i++){
        page=PAGE_HOME;advanced_detail=false;
        fm1_ms+=GLO_DOUBLE_MS+1;
        if(i==1)panel_buttons(glo|(1u<<keys[i]),0);
        else{
            press(BTN_GLO);
            if(i==2){
                fm1_ms+=HELP_HOLD_MS;
                used=0;help=1;panel_render();assert(help_visible);
            }
            press(keys[i]);
        }
        assert(page==PAGE_ADVANCED && advanced_detail && advanced_row==rows[i]);
        assert(glo_shortcut_used && global_row==GLO_ADVANCED);
        if(i==1)assert(net.screen==NET_LIST);
        press(BTN_HOME); /* Holding GLO cannot fire a second shortcut. */
        release(BTN_GLO);
        assert(page==PAGE_ADVANCED && advanced_detail && advanced_row==rows[i] && !glo_held);
        help=0;review();assert(!help_visible);
        press(BTN_OCT_DOWN);assert(page==PAGE_ADVANCED && !advanced_detail);
    }
    page=PAGE_GLO;global_confirmation=GLO_RESET+1;
    press(BTN_GLO);press(BTN_HOME);release(BTN_GLO);
    assert(page==PAGE_GLO && global_confirmation==GLO_RESET+1);
    global_confirmation=0;
    page=PAGE_ADVANCED;advanced_detail=true;advanced_row=ADV_RADIO;
    mdma_radio_level=100;
    enc[ENC_KNOB1]=-50;panel_scan_knobs();assert(mdma_radio_level==50);
    enc[ENC_KNOB1]=-200;panel_scan_knobs();assert(mdma_radio_level==0);
    enc[ENC_KNOB1]=200;panel_scan_knobs();assert(mdma_radio_level==100);
    page=PAGE_HOME;advanced_detail=false;advanced_row=0;
}

static void fx_menu_gesture(void)
{
    page=PAGE_HOME;selected_layer=1;vocal_focus=false;sample_focus=true;
    advanced_fx_menu=false;advanced_detail=false;session_fx_state=SESSION_FX_IDLE;knob_bank=BANK_MIX;
    unsigned state=creative_state();
    fm1_ms=UINT32_MAX-40;
    press(BTN_FX);release(BTN_FX);
    assert(page==PAGE_HOME && creative_state()==state);
    fm1_ms+=90;press(BTN_FX);release(BTN_FX);
    assert(page==PAGE_ADVANCED && advanced_fx_menu && !advanced_detail && creative_state()==state);
    press(BTN_OCT_DOWN);assert(page==PAGE_HOME && sample_list());
    press(BTN_FX);release(BTN_FX);
    fm1_ms+=FX_DOUBLE_MS+1;panel_buttons(0,0);
    assert(sample_list() && knob_bank==BANK_FX && creative_state()==state);
    if(creative_ready()){
        unsigned fx=post_controls[POST_SAMPLE].fx[0];
        enc[ENC_KNOB1]=1;panel_scan_knobs();assert(post_controls[POST_SAMPLE].fx[0]==fx+1);
    }
    press(BTN_FX);release(BTN_FX);fm1_ms+=FX_DOUBLE_MS+1;panel_buttons(0,0);
    assert(sample_list() && knob_bank==BANK_EQ && creative_state()==state);
    press(BTN_FX);release(BTN_FX);fm1_ms+=FX_DOUBLE_MS+1;panel_buttons(0,0);
    assert(sample_list() && knob_bank==BANK_MIX && creative_state()==state);
    sample_focus=false;vocal_focus=true;
    for(unsigned delay=FX_DOUBLE_MS-1;delay<=FX_DOUBLE_MS+1;delay++){
        knob_bank=BANK_MIX;
        unsigned pitch=vocal_control[0];
        post_controls[POST_VOCAL].fx[0]=0;
        press(BTN_FX);release(BTN_FX);fm1_ms+=delay;
        panel_buttons(0,0);enc[ENC_KNOB1]=12;panel_scan_knobs();
        assert(knob_bank==BANK_FX && vocal_control[0]==pitch && post_controls[POST_VOCAL].fx[0]==12);
    }
    knob_bank=BANK_MIX;
    vocal_focus=false;
    assert(page==PAGE_HOME);
    press(BTN_FX);fm1_ms+=LIVE_FX_HOLD_MS;panel_buttons(0,0);assert(live_ready && !fx_picker);
    release(BTN_FX);assert(page==PAGE_HOME && !live_ready && !fx_picker && !advanced_fx_menu);
    sample_focus=true;
    press(BTN_FX);fm1_ms+=LIVE_FX_HOLD_MS;panel_buttons(0,0);
    assert(live_ready && sample_list() && session_fx_state==SESSION_FX_IDLE);
    release(BTN_FX);assert(sample_list() && !live_ready && creative_state()==state);
    sample_focus=false;
}

static void global_scope(void)
{
    const unsigned previous_city=active_city,previous_skin=panel_skin;
    const GlobalPreferences previous=preferences_current();
    const int previous_display=display_options();
    page=PAGE_GLO;
    enc[ENC_KNOB1]=1;enc[ENC_KNOB2]=1;panel_scan_knobs();
    assert(global_release==previous.release && global_swing==previous.swing);
    page=PAGE_ADVANCED;advanced_detail=true;advanced_row=ADV_CITY_TEMPO;
    enc[ENC_KNOB2]=1;enc[ENC_KNOB3]=3;panel_scan_knobs();
    page=PAGE_GLO;advanced_detail=false;
    global_row=GLO_WALLPAPER;enc[ENC_ALGORITHM]=1;panel_scan_knobs();
    GlobalPreferences expected=preferences_current();
    const int display=display_options();
    assert(panel_global_heading());
    for(unsigned i=0;i<FACTORY_COUNT;i++){
        city_select(i,false);
        for(unsigned skin=0;skin<SKIN_COUNT;skin++){
            panel_skin=skin;
            GlobalPreferences current=preferences_current();
            current.skin=expected.skin;
            assert(!memcmp(&current,&expected,sizeof expected) && display_options()==display);
        }
    }
    preferences_restore(&expected,display);
    assert(display_options()==display && global_swing==expected.swing && global_release==expected.release);
    preferences_restore(&previous,previous_display);
    city_select(previous_city,false);panel_skin=previous_skin;page=PAGE_HOME;
}

static void test_scene_clock(void)
{
    SceneFlow f={0};
    unsigned trace[64];
    flow_mode=FLOW_RANDOM;
    for(unsigned run=0;run<2;run++)for(unsigned bar=0;bar<64;bar++){
        unsigned scene=flow_next(&f,bar,2,3);
        assert(scene<4);
        if(!run)trace[bar]=scene;
        else assert(scene==trace[bar]);
    }
    flow_controls[1]=0;
    for(unsigned bar=0;bar<64;bar++)assert(flow_next(&f,bar,2,1)==1);
    flow_controls[1]=100;flow_controls[2]=2;
    flow_mode=FLOW_WALK;
    active_city=playing_city=0;queued_city=CITY_COUNT;
    select_scene(0,0);groove_publish();
    groove_enabled=GROOVE_DRUMS;qa_running=1;
    for(unsigned source=1;source<=2;source++){
        qa_source=source;
        ++qa_start_serial;
        for(unsigned tick=1;tick<=64;tick++){
            int32_t buffer[512]={0};
            qa_ticks=tick;groove_audio(buffer,256,false);
            assert(live_scene==(((tick-1)/16)%2));
            assert(!groove_edits[0].scene);
        }
    }
    flow_mode=FLOW_OFF;
}

/* Replay the RC2 report with a connected station model and repeated
 * full and partial redraws. Real DMA and interrupts require a device. */
static void keyboard_and_midi(void)
{
    net.active=true;net.state=NET_CONNECTED;net.ip=0xc0000201u;
    global_row=GLO_ADVANCED;
    for(unsigned skin=0;skin<3;skin++){
        panel_skin=skin;
        for(unsigned run=0;run<8;run++){
            page=PAGE_ADVANCED;advanced_row=ADV_WIFI;advanced_detail=false;
            press(BTN_OCT_UP);
            enc[ENC_SELECT]=1;panel_scan_knobs();press(BTN_OCT_UP);
            assert(net.screen==NET_NAME);
            press(BTN_OCT_UP);
            enc[ENC_SELECT]=-2;panel_scan_knobs();press(BTN_OCT_UP);
            assert(net.screen==NET_PASS);
            for(unsigned k=0;k<network_choices();k++){
                enc[ENC_SELECT]=run%2?-1:1;panel_scan_knobs();
                if(k<63 && net.key<NET_DONE)press(BTN_OCT_UP);
                review();
            }
            press(BTN_OCT_DOWN);press(BTN_OCT_DOWN);
            assert(!net.len && !advanced_detail);
            advanced_row=ADV_MIDI;
            press(BTN_OCT_UP);assert(page==PAGE_MIDI);review();
            press(BTN_OCT_DOWN);assert(page==PAGE_ADVANCED);
        }
    }
    cv_begin(240,38,0);
    cv_px[240*38]=0x1234;
    soft_rect(-2,31,228,22,0xffff);
    assert(cv_px[240*38]==0x1234);
}

static void map_session_layers(void)
{
    for(unsigned skin=0;skin<SKIN_COUNT;skin++){
        panel_skin=skin;page=PAGE_STAGE;selected_layer=1;
        creative_mock_ready=false;used=0;help=0;panel_stage();
        bool voice_present=false,empty_present=false;
        for(unsigned i=0;i<used;i++){
            empty_present|=!strcmp(labels[i],"SAMPLE");
            voice_present|=!strcmp(labels[i],"VOCAL");
        }
        assert(voice_present && empty_present);
        for(unsigned view=0;view<3;view++){
            page=view==0?PAGE_HOME:view==1?PAGE_STAGE:PAGE_MIX;
            panel_select_layer(layer_order[5]);knob_bank=BANK_MIX;
            for(unsigned i=0;i<2;i++){
                enc[ENC_SELECT]=1;panel_scan_knobs();
                unsigned post=i?POST_SAMPLE:POST_VOCAL;
                assert(list_selected(LAYER_COUNT+post) && knob_bank==BANK_MIX);
                for(unsigned k=0;k<4;k++){
                    unsigned old=post_controls[post].mix[k];
                    int d=old?-1:1;
                    enc[ENC_KNOB1+k]=d;panel_scan_knobs();
                    assert(post_controls[post].mix[k]==old+d);
                    enc[ENC_KNOB1+k]=-d;panel_scan_knobs();
                }
                review();
            }
            choose_session_bank(BANK_SOUND);assert(knob_bank==BANK_SOUND && sample_list());
            press(BTN_OCT_DOWN);assert(vocal_list() && knob_bank==BANK_SOUND);
            press(BTN_OCT_UP);assert(sample_list() && knob_bank==BANK_SOUND);
            choose_session_bank(BANK_MIX);assert(knob_bank==BANK_MIX);
            enc[ENC_SELECT]=1;panel_scan_knobs();assert(list_selected(layer_order[0]));
            enc[ENC_SELECT]=-1;panel_scan_knobs();assert(sample_list());
            enc[ENC_SELECT]=-1;panel_scan_knobs();assert(vocal_list());
            enc[ENC_SELECT]=-1;panel_scan_knobs();assert(list_selected(layer_order[5]));
        }
        page=PAGE_STAGE;
        creative_mock_ready=true;
        for(unsigned value=0;value<=127;value+=127){
            for(unsigned l=0;l<6;l++){panel_mix[active_city][l][MIX_PAN]=value;panel_mix[active_city][l][MIX_FLT]=value;}
            for(unsigned p=0;p<POST_COUNT;p++){post_controls[p].mix[MIX_PAN]=value;post_controls[p].mix[MIX_FLT]=value;}
            used=0;help=0;panel_stage();
            bool sample=false,vocal=false;
            for(unsigned i=0;i<used;i++){
                sample|=!strcmp(labels[i],"SAMPLE");
                vocal|=!strcmp(labels[i],"VOCAL");
            }
            assert(sample && vocal);
        }
    }
    creative_mock_ready=false;panel_defaults();page=PAGE_HOME;
}

static void test_help_live_fx(void)
{
    page=PAGE_HOME;knob_bank=BANK_MIX;
    press(BTN_FX);enc[ENC_KNOB1]=-5;panel_scan_knobs();
    assert(fx_held && gesture_active);
    press(BTN_GLO);fm1_ms+=HELP_HOLD_MS+1;
    for(unsigned skin=0;skin<SKIN_COUNT;skin++){
        panel_skin=skin;used=0;help=1;panel_help();++frames;
        bool active=false,ends=false;
        for(unsigned i=0;i<used;i++){
            active|=!strcmp(labels[i],"LIVE EFFECT ACTIVE");
            ends|=!strcmp(labels[i],"RELEASE FX");
        }
        assert(active && ends);
    }
    release(BTN_FX);release(BTN_GLO);
    help=0;
}

static void test_deck_link(void)
{
    assert(mdma_link_packet(MDMA_LINK_CC_UP)==0x0114bf0bu);
    assert(mdma_link_packet(MDMA_LINK_CC_DOWN)==0x7f14bf0bu);
    assert(!mdma_link_packet(64));
    assert(mdma_link_recent(3,UINT32_MAX-6) && !mdma_link_recent(13,UINT32_MAX-6));
    page=PAGE_ADVANCED;advanced_detail=true;advanced_row=ADV_USB;
    mdma_usb_level=20;link_test_usb=false;capture_source=CAP_MIX;
    mdma_link_disarm(&deck_link);
    enc[ENC_KNOB1]=2;panel_scan_knobs();
    assert(!deck_link.armed && mdma_usb_level==22);
    enc[ENC_KNOB1]=3;enc[ENC_KNOB3]=1;panel_scan_knobs();
    assert(!deck_link.armed && !deck_link.pending && mdma_usb_level==22);
    link_test_usb=true;
    enc[ENC_KNOB1]=9;enc[ENC_KNOB3]=1;panel_scan_knobs();
    assert(deck_link.armed && !deck_link.pending && mdma_usb_level==22);
    for(unsigned skin=0;skin<SKIN_COUNT;skin++){
        panel_skin=skin;used=0;help=0;panel_advanced();assert(used);++frames;
        used=0;help=1;panel_help();assert(used);++frames;
    }
    /* Help does not transfer K1 to local playback or emit fresh CC20. */
    panel_buttons(1u<<BTN_GLO,0);
    fm1_ms+=HELP_HOLD_MS+1;
    enc[ENC_KNOB1]=50;enc[ENC_KNOB3]=-1;panel_scan_knobs();
    assert(deck_link.armed && !deck_link.pending && mdma_usb_level==22);
    panel_buttons(0,1u<<BTN_GLO);
    assert(advanced_detail && advanced_row==ADV_USB && deck_link.armed);
    enc[ENC_KNOB1]=5;enc[ENC_KNOB2]=1;panel_scan_knobs();
    assert(deck_link.pending==MDMA_LINK_CC_UP && capture_source==CAP_SYNTH && mdma_usb_level==22);
    enc[ENC_KNOB1]=-3;panel_scan_knobs();
    assert(deck_link.pending==MDMA_LINK_CC_DOWN && mdma_usb_level==22);
    link_test_usb=false;enc[ENC_KNOB1]=3;panel_scan_knobs();
    assert(!deck_link.pending && !deck_link.armed && deck_link.lost && mdma_usb_level==22);
    panel_buttons(1u<<BTN_GLO,0);fm1_ms+=HELP_HOLD_MS+1;panel_scan_knobs();
    assert(deck_link.lost && mdma_usb_level==22);
    panel_buttons(0,1u<<BTN_GLO);
    enc[ENC_KNOB1]=10;enc[ENC_KNOB3]=1;panel_scan_knobs();
    assert(deck_link.lost && mdma_usb_level==22 && !deck_link.pending);
    link_test_usb=true;enc[ENC_KNOB1]=10;panel_scan_knobs();
    assert(deck_link.lost && mdma_usb_level==22 && !deck_link.pending);
    used=0;help=0;panel_advanced();assert(used);++frames;
    enc[ENC_KNOB3]=-1;enc[ENC_KNOB1]=10;panel_scan_knobs();
    assert(!deck_link.lost && mdma_usb_level==22);
    enc[ENC_KNOB1]=1;panel_scan_knobs();assert(mdma_usb_level==23);
    enc[ENC_KNOB3]=1;panel_scan_knobs();
    assert(deck_link.armed && !deck_link.pending);
    page=PAGE_HOME;panel_scan_knobs();
    assert(!deck_link.armed && !deck_link.pending);
    mdma_usb_level=0;capture_source=CAP_MIX;link_test_usb=false;
}

static void check_held_session_knobs(void)
{
    unsigned direction=arp_direction,rate=arp_rate,octaves=arp_octaves,gate=arp_gate;
    unsigned held=arp_keys;
    assert(arp_target && arp_on && held);
    for(int sign=1;sign>=-1;sign-=2){
        enc[ENC_KNOB1]=sign;
        enc[ENC_KNOB2]=rate==3?-sign:sign;
        enc[ENC_KNOB3]=octaves==3?-sign:sign;
        enc[ENC_KNOB4]=gate==95?-sign:sign;
        panel_scan_knobs();
        assert(arp_keys==held);
        if(sign==1)assert(arp_direction!=direction && arp_rate!=rate &&
                          arp_octaves!=octaves && arp_gate!=gate);
    }
    assert(arp_direction==direction && arp_rate==rate && arp_octaves==octaves && arp_gate==gate);
}

static void test_capture_transport(void)
{
    page=PAGE_HOME;stage_enabled=false;sample_focus=true;vocal_focus=false;
    knob_bank=BANK_MIX;qa_source=qa_running=0;
    panel_set_layers(0);
    creative_mock_ready=true;creative_mock_bar=false;creative_mock_state=CREATIVE_LOOP;
    press(BTN_PLAY);
    assert(qa_ready_mask==(GROOVE_DRUMS|GROOVE_BASS) && creative_state()==CREATIVE_LOOP && sample_list());
    press(BTN_SEL);assert(creative_state()==CREATIVE_LIVE);
    sample_open(SAMPLE_CAPTURE);
    creative_mock_state=CREATIVE_CAPTURE;
    const unsigned old_layer=selected_layer;
    assert(panel_key(10) && qa_ready_mask==GROOVE_BASS && selected_layer==old_layer && sample_editor());
    assert(panel_key(13) && !qa_ready_mask);
    sample_pattern.solo=1;
    assert(panel_key(10) && sample_pattern.solo && qa_ready_mask==GROOVE_DRUMS);
    assert(panel_key(10) && !qa_ready_mask);
    sample_pattern.solo=0;
    sample_loop_tone=sample_chop_fx=0;
    enc[ENC_KNOB1]=1;enc[ENC_KNOB2]=1;panel_scan_knobs();
    assert(!sample_chop_fx && !sample_loop_tone);
    creative_mock_state=CREATIVE_LIVE;
    sample_capture_loop=false;
    enc[ENC_KNOB1]=1;panel_scan_knobs();assert(!sample_capture_loop && sample_chop_fx==1);
    enc[ENC_KNOB2]=1;panel_scan_knobs();assert(sample_capture_loop && !sample_loop_tone);
    enc[ENC_KNOB2]=1;panel_scan_knobs();assert(sample_loop_tone==1);
    creative_mock_state=CREATIVE_CAPTURE;
    assert(panel_key(3) && panel_scene()==1);
    press(BTN_PLAY);
    assert(qa_ready_mask==(GROOVE_DRUMS|GROOVE_BASS) && creative_state()==CREATIVE_CAPTURE);
    page=PAGE_HOME;sample_focus=false;vocal_focus=true;vocal_mode=VOCAL_LOOP;
    const unsigned cmd=vocal_command;
    press(BTN_PLAY);assert(!qa_ready_mask && vocal_command==cmd && vocal_list());
    press(BTN_SEQ);assert(page==PAGE_VOCAL_SEQ);press(BTN_PLAY);
    assert(qa_ready_mask==(GROOVE_DRUMS|GROOVE_BASS) && vocal_command==cmd);
    assert(panel_key(25) && mdma_session_muted && !qa_ready_mask);
    press(BTN_PLAY);
    assert(mdma_session_muted && !qa_ready_mask && !groove_enabled);
    assert(panel_key(25) && !mdma_session_muted && !qa_ready_mask && vocal_command==cmd);
    vocal_active=0;vocal_beat_on=false;
    press(BTN_ARP);assert(page==PAGE_PERF && arp_on && arp_target==ARP_VOCAL);
    const unsigned midi=melody_midi_event[4];
    enc[ENC_KNOB4]=-100;panel_scan_knobs();assert(arp_gate==5);
    assert(panel_key(0) && arp_keys==1);
    fm1_ms=arp_due;arp_poll();
    assert((vocal_command&3)==SAY_WORD && ((vocal_command>>2)&31)<12 &&
           melody_midi_event[4]==midi && !arp_note);
    check_held_session_knobs();
    fm1_ms=arp_off-1;arp_poll();assert((vocal_command&3)==SAY_WORD);
    fm1_ms=arp_off;arp_poll();assert((vocal_command&3)==SAY_STOP);
    press(BTN_ARP);assert(page==PAGE_VOCAL_SEQ && !arp_keys && !arp_target);
    press(BTN_EDIT);assert(vocal_typing);press(BTN_OCT_DOWN);assert(!vocal_typing);
    page=PAGE_HOME;vocal_focus=false;sample_focus=true;
    creative_mock_state=CREATIVE_LIVE;
    press(BTN_ARP);assert(page==PAGE_PERF && arp_target==ARP_SAMPLE);
    enc[ENC_KNOB4]=100;panel_scan_knobs();assert(arp_gate==95);
    enc[ENC_KNOB4]=-30;panel_scan_knobs();assert(arp_gate==65);
    press(BTN_SEL);assert(page==PAGE_PERF && !arp_on);
    press(BTN_ARP);assert(sample_list());
    creative_mock_bar=true;creative_mock_state=CREATIVE_LOOP;
    press(BTN_ARP);assert(arp_on && !arp_session_blocked && panel_key(0));
    arp_poll();check_held_session_knobs();arp_keys=0;arp_poll();press(BTN_ARP);
    creative_mock_bar=false;creative_mock_state=CREATIVE_LIVE;
    creative_mock_ready=false;
    press(BTN_ARP);assert(page==PAGE_PERF && !arp_on && arp_target==ARP_SAMPLE &&
                          !strcmp(panel_event,"CAPTURE AUDIO FIRST"));
    press(BTN_SEL);assert(!arp_on);
    enc[ENC_KNOB1]=1;panel_scan_knobs();assert(!panel_event);
    panel_show();fm1_ms+=120;used=0;help=0;panel_render();
    bool blocked_label=false,blocked_reason=false;
    for(unsigned i=0;i<used;i++){
        blocked_label|=!strcmp(labels[i],"BLOCKED");
        blocked_reason|=!strcmp(labels[i],"CAPTURE AUDIO FIRST");
        assert(strcmp(labels[i],"PLAY WHITE KEYS"));
    }
    assert(blocked_label && blocked_reason);
    used=0;help=1;panel_help();
    blocked_reason=false;
    for(unsigned i=0;i<used;i++){
        blocked_reason|=!strcmp(labels[i],"CAPTURE AUDIO FIRST");
        assert(strcmp(labels[i],"PLAY NOTES"));
    }
    assert(blocked_reason);
    press(BTN_ARP);assert(sample_list());
    advanced_open_menu(false,PAGE_GLO);
    assert(advanced_menu_rows()[advanced_menu_count()-1]==ADV_FACTORY);
    advanced_row=ADV_FACTORY;press(BTN_OCT_UP);
    assert(advanced_detail && panel_modal());
    panel_buttons((1u<<BTN_PLAY)|(1u<<BTN_SEL),0);
    assert(advanced_detail && panel_modal());press(BTN_OCT_DOWN);assert(!advanced_detail);
    global_confirmation=0;
    page=PAGE_HOME;sample_focus=false;audition_buttons=1u<<BTN_LFO;audition_held=true;listen_mask=2;
    panel_buttons(1u<<BTN_PLAY,1u<<BTN_LFO);
    assert(!audition_buttons && !audition_held && listen_mask==63);
    page=PAGE_HOME;vocal_focus=false;
}

static void test_list_session_alignment(void)
{
    page=PAGE_HOME;sample_focus=true;vocal_focus=false;knob_bank=BANK_ENV;
    creative_mock_ready=false;creative_mock_state=CREATIVE_LIVE;
    vocal_active=0;vocal_beat_on=false;mdma_session_muted=false;
    for(unsigned skin=0;skin<3;skin++){
        panel_skin=skin;used=0;help=0;panel_home();
        bool vocal_off=false,sample_off=false;
        for(unsigned i=0;i<used;i++){
            assert(strcmp(labels[i],"NEXT TAKE") && strcmp(labels[i],"ADSR"));
            if(!strcmp(labels[i],"OFF")){
                assert(runs[i].x==128 && runs[i].end<171);
                vocal_off|=runs[i].y==list_y(6)+6;
                sample_off|=runs[i].y==list_y(7)+6;
            }
        }
        assert(vocal_off && sample_off);
    }
    sample_focus=false;knob_bank=BANK_MIX;
}

static void test_contour_return(void)
{
    page=PAGE_HOME;stage_enabled=false;mix_calibration=false;
    for(unsigned voice=0;voice<3;voice++){
        sample_focus=voice==1;vocal_focus=voice==2;
        for(unsigned base=BANK_MIX;base<=BANK_EQ;base++){
            knob_bank=base;
            tap_key(BTN_ENV);assert(knob_bank==BANK_ENV);review();
            tap_key(BTN_LFO);assert(knob_bank==BANK_LFO);review();
            tap_key(BTN_LFO);assert(knob_bank==base);review();
            tap_key(BTN_LFO);assert(knob_bank==BANK_LFO);
            tap_key(BTN_ENV);assert(knob_bank==BANK_ENV);
            tap_key(BTN_ENV);assert(knob_bank==base);
        }
    }
    sample_focus=vocal_focus=false;
}

static void test_session_modulation(void)
{
    page=PAGE_HOME;stage_enabled=false;mix_calibration=false;
    for(unsigned voice=0;voice<2;voice++){
        const unsigned layer=voice?POST_VOCAL:POST_SAMPLE,other=voice?POST_SAMPLE:POST_VOCAL;
        sample_focus=!voice;vocal_focus=voice;knob_bank=BANK_MIX;lab_slot=0;
        press(BTN_EDIT);press(BTN_ENV);release(BTN_ENV);release(BTN_EDIT);
        assert(page==PAGE_LAB && lab_tab==LAB_ENV && editor_post==layer+1);review();
        unsigned other_attack=session_mod[other][0],attack=session_mod[layer][0];
        ModContour original=contours[selected_layer];
        enc[ENC_KNOB1]=1;enc[ENC_ALGORITHM]=1;enc[ENC_SELECT]=1;panel_scan_knobs();
        assert(session_mod[layer][0]==attack+1 && session_mod[other][0]==other_attack);
        ModContour after=contours[selected_layer];
        assert(!memcmp(&original,&after,sizeof original));
        enc[ENC_KNOB1]=-1;panel_scan_knobs();
        press(BTN_ENV);release(BTN_ENV);assert(page==PAGE_HOME);
        assert(voice?vocal_list():sample_list());
        press(BTN_EDIT);press(BTN_LFO);release(BTN_LFO);release(BTN_EDIT);
        assert(page==PAGE_LAB && lab_tab==LAB_MATRIX && editor_post==layer+1);
        for(unsigned slot=0;slot<4;slot++){
            assert(lab_slot==slot);review();
            unsigned depth=5+slot*4,old=session_mod[layer][depth],untouched=session_mod[other][depth];
            int delta=old==127?-1:1;
            enc[ENC_KNOB3]=delta;panel_scan_knobs();
            assert(session_mod[layer][depth]==old+delta && session_mod[other][depth]==untouched);
            enc[ENC_KNOB3]=-delta;panel_scan_knobs();
            enc[ENC_SELECT]=1;panel_scan_knobs();
        }
        press(BTN_LFO);release(BTN_LFO);assert(voice?vocal_list():sample_list());
        press(BTN_FX);enc[ENC_SELECT]=-1;panel_scan_knobs();
        assert(fx_picker && fx_choice==BANK_LFO);review();
        release(BTN_FX);assert(knob_bank==BANK_LFO);
        for(unsigned bank=0;bank<2;bank++){
            tap_key(bank?BTN_LFO:BTN_ENV);
            assert(knob_bank==(bank?BANK_LFO:BANK_ENV));review();
            if(bank){
                unsigned old_mode=sample_playback,old_vocal=vocal_mode;
                enc[ENC_ALGORITHM]=1;panel_scan_knobs();assert(lab_slot==1);
                assert(sample_playback==old_mode && vocal_mode==old_vocal);
            }
            for(unsigned k=0;k<4;k++){
                static const unsigned layout[]={2,3,1,0};
                unsigned index=bank?4+4*lab_slot+layout[k]:k;
                unsigned saved=session_mod[layer][index],peer=session_mod[other][index];
                enc[ENC_KNOB1+k]=200;panel_scan_knobs();
                assert(session_mod[layer][index]==127 && session_mod[other][index]==peer);
                enc[ENC_KNOB1+k]=-200;panel_scan_knobs();
                assert(!session_mod[layer][index] && session_mod[other][index]==peer);
                enc[ENC_KNOB1+k]=saved;panel_scan_knobs();
                assert(session_mod[layer][index]==saved);
            }
        }
    }
}

static void test_session_navigation(void)
{
    page=PAGE_HOME;stage_enabled=false;sample_focus=true;vocal_focus=false;
    knob_bank=BANK_MIX;creative_mock_ready=true;creative_mock_bar=false;
    creative_mock_state=CREATIVE_GRAIN;sample_pattern.mode=SAMPLE_FREE;
    sample_playback=SAMPLE_LOOP;sample_beat_mode=SAMPLE_DERIVE;
    sample_pattern.hits=0x8001;sample_capture_loop=false;
    enc[ENC_ALGORITHM]=1;panel_scan_knobs();
    assert(sample_playback==SAMPLE_BEAT && sample_pattern.mode==SAMPLE_DERIVE &&
           sample_pattern.hits==0x8001 && creative_ready() && creative_state()==CREATIVE_LIVE);
    tap_key(BTN_SEL);assert(creative_playing(creative_state()));
    sample_playback=SAMPLE_LOOP;sample_pattern.mode=SAMPLE_FREE;creative_mock_state=CREATIVE_GRAIN;
    for(unsigned bank=0;bank<=BANK_LFO;bank++){
        knob_bank=bank;tap_key(BTN_EDIT);
        assert(sample_editor() && sample_bank==SAMPLE_TRIM);
        press(BTN_HOME);assert(sample_list());
    }
    knob_bank=BANK_MIX;
    press(BTN_HOME);
    press(BTN_ENV);release(BTN_ENV);assert(sample_list() && knob_bank==BANK_ENV);
    const PostControls mix=post_controls[POST_SAMPLE];
    const ModContour contour=contours[selected_layer];
    const ModRoute route=routes[selected_layer][lab_slot];
    enc[ENC_KNOB1]=1;panel_scan_knobs();
    assert(!memcmp((const void *)&contours[selected_layer],&contour,sizeof contour));
    press(BTN_LFO);release(BTN_LFO);assert(sample_list() && knob_bank==BANK_LFO);
    enc[ENC_KNOB1]=1;panel_scan_knobs();
    assert(!memcmp((const void *)&routes[selected_layer][lab_slot],&route,sizeof route));
    assert(!memcmp((const void *)&post_controls[POST_SAMPLE],&mix,sizeof mix));
    press(BTN_LFO);fm1_ms+=250;panel_buttons(0,0);release(BTN_LFO);
    assert(sample_list() && listen_mask==63);
    press(BTN_EDIT);press(BTN_FX);release(BTN_FX);release(BTN_EDIT);
    assert(sample_editor() && sample_bank==SAMPLE_TRIM && creative_state()==CREATIVE_GRAIN);
    press(BTN_ENV);assert(clear_armed);
    const bool format=sample_capture_loop;
    enc[ENC_ALGORITHM]=2;panel_scan_knobs();press(BTN_OCT_UP);
    assert(!clear_armed && creative_ready() && sample_capture_loop==format &&
           creative_state()==CREATIVE_GRAIN);
    press(BTN_HOME);sample_focus=false;vocal_focus=true;knob_bank=BANK_MIX;
    press(BTN_FX);enc[ENC_KNOB1]=2;panel_scan_knobs();
    assert(fx_held && gesture_active);
    panel_buttons(1u<<BTN_EDIT,1u<<BTN_FX);release(BTN_EDIT);
    assert(!gesture_active && !fx_held && !edit_held && knob_bank==BANK_MIX);
    press(BTN_EDIT);panel_buttons(1u<<BTN_FX,1u<<BTN_EDIT);release(BTN_FX);
    assert(!vocal_typing && vocal_list());
    session_fx_state=SESSION_FX_IDLE;knob_bank=BANK_MIX;
    vocal_mode=VOCAL_LOOP;
    for(unsigned bank=0;bank<=BANK_LFO;bank++){
        knob_bank=bank;tap_key(BTN_EDIT);assert(vocal_typing);
        press(BTN_OCT_DOWN);assert(!vocal_typing && vocal_list());
    }
    press(BTN_EDIT);press(BTN_FX);release(BTN_FX);release(BTN_EDIT);assert(vocal_typing);
    press(BTN_OCT_DOWN);assert(!vocal_typing);
}

static void test_global_op11(void)
{
    static const unsigned views[]={PAGE_SEQ,PAGE_SEQ,PAGE_LAB,PAGE_PERF,
        PAGE_HOME,PAGE_HOME,PAGE_HOME,PAGE_HOME,PAGE_VOCAL_SEQ,PAGE_ADVANCED};
    const unsigned pair=GROOVE_DRUMS|GROOVE_BASS;
    qa_source=qa_running=0;vocal_typing=false;vocal_mode=VOCAL_BEAT;
    for(unsigned layer=0;layer<LAYER_COUNT;layer++)panel_mix[active_city][layer][MIX_VOL]=80;
    post_controls[POST_VOCAL].mix[MIX_VOL]=80;
    post_controls[POST_SAMPLE].mix[MIX_VOL]=80;
    creative_mock_ready=true;creative_mock_state=CREATIVE_LOOP;
    vocal_beat_on=true;
    const unsigned cmd=vocal_command;
    for(unsigned i=0;i<sizeof views/sizeof *views;i++){
        page=views[i];seq_layer=i==1?1:0;lab_tab=LAB_GROUPS;
        stage_enabled=false;advanced_detail=page==PAGE_ADVANCED;advanced_row=ADV_SAMPLER;
        vocal_focus=i==6 || page==PAGE_VOCAL_SEQ;sample_focus=i==7 || page==PAGE_ADVANCED;
        selected_layer=i==4?0:i==5?1:2;
        arp_target=ARP_SYNTH;arp_on=page==PAGE_PERF;
        drum_mutes=5;
        panel_set_layers(pair|GROOVE_PLUCK);
        assert(panel_key(25) && mdma_session_muted && !qa_ready_mask && !groove_enabled);
        assert(drum_mutes==5 && arp_on==(page==PAGE_PERF));
        assert(vocal_beat_on && vocal_command==cmd && creative_state()==CREATIVE_LOOP);
        assert(panel_key(25) && !mdma_session_muted && qa_ready_mask==(pair|GROOVE_PLUCK));
        assert(drum_mutes==5 && arp_on==(page==PAGE_PERF));
        for(unsigned mask=0;mask<=pair;mask++){
            panel_set_layers(mask|GROOVE_PLUCK);
            press(BTN_PLAY);
            assert(qa_ready_mask==(GROOVE_PLUCK|(mask?0:pair)));
            press(BTN_PLAY);
            assert(qa_ready_mask==(GROOVE_PLUCK|(mask?pair:0)));
            assert(vocal_command==cmd && vocal_beat_on && creative_state()==CREATIVE_LOOP);
        }
    }
    qa_source=1;qa_running=0;page=PAGE_HOME;sample_focus=false;vocal_focus=true;
    panel_set_layers(GROOVE_DRUMS|GROOVE_PLUCK);
    assert(panel_key(25) && mdma_session_muted);
    press(BTN_PLAY);
    assert(!qa_ready_mask && !groove_enabled);
    assert(panel_key(25) && qa_ready_mask==GROOVE_PLUCK && !groove_enabled);
    press(BTN_PLAY);
    assert(qa_ready_mask==(pair|GROOVE_PLUCK) && !groove_enabled);
    qa_running=1;press(BTN_PLAY);
    assert(qa_ready_mask==GROOVE_PLUCK && groove_enabled==GROOVE_PLUCK);
    qa_source=qa_running=0;
    for(unsigned skin=0;skin<3;skin++){
        panel_skin=skin;
        for(unsigned muted=0;muted<2;muted++){
            used=help=0;panel_home();
            for(unsigned row=6;row<8;row++){
                bool present=false;
                for(unsigned j=0;j<used;j++)if(runs[j].x==128 && runs[j].y==list_y(row)+6){
                    assert(!strcmp(labels[j],muted?"OFF":"ON"));
                    present=true;
                }
                assert(present);
            }
            assert(panel_key(25));
        }
    }
    puts("OP11 global across focus and editors; PLAY pair, external clock and session ON/OFF passed");
}

static void test_mix_menu_back_and_meters(void)
{
    for(unsigned skin=0;skin<3;skin++){
        panel_skin=skin;page=PAGE_MIX;sample_focus=false;vocal_focus=true;
        stage_enabled=false;knob_bank=BANK_MIX;mix_calibration=false;
        const unsigned bpm=groove_edits[active_city].bpm;
        press(BTN_SEL);
        assert(page==PAGE_MIX_TOOLS && mix_tool==MIX_LEVELS);
        for(unsigned item=0;item<MIX_TOOL_COUNT;item++){
            assert(page==PAGE_MIX_TOOLS && mix_tool==item);
            tap_key(BTN_OCT_UP);
            if(item==MIX_LEVELS){
                assert(page==PAGE_LAB && lab_tab==LAB_LIVE);
                used=0;panel_lab();
                for(unsigned i=0;i<LIST_COUNT;i++){
                    const unsigned l=list_layer(i);
                    const char *name=l<LAYER_COUNT?layer_label[l]:l==LAYER_COUNT+POST_VOCAL?"VOCAL":"SAMPLE";
                    bool found=false;
                    for(unsigned j=0;j<used;j++)found|=!strcmp(labels[j],name) && runs[j].x==12;
                    assert(found);
                }
            }else if(item==MIX_SCOPE){
                assert(page==PAGE_LAB && lab_tab==LAB_SCOPE);
                assert(list_layer(scope_strip)==LAYER_COUNT+POST_VOCAL);
                for(unsigned i=0;i<LIST_COUNT;i++){
                    const unsigned l=list_layer(scope_strip);
                    const char *name=l<LAYER_COUNT?layer_label[l]:l==LAYER_COUNT+POST_VOCAL?"VOCAL":"SAMPLE";
                    bool full_mix=false,meter=false;
                    used=0;panel_lab();
                    for(unsigned j=0;j<used;j++){
                        full_mix|=!strcmp(labels[j],"FULL MIX");
                        meter|=!strcmp(labels[j],name) && runs[j].x==10;
                    }
                    assert(full_mix && meter);
                    enc[ENC_SELECT]=1;panel_scan_knobs();
                }
            }else if(item==MIX_STUDIO){
                assert(page==PAGE_LAB && lab_tab==LAB_STUDIO && studio_page==10);
            }else if(item==MIX_TEST){
                assert(page==PAGE_MIX && mix_calibration);
                const unsigned city=active_city,layer=selected_layer,variant=layer_variation[city][layer];
                enc[ENC_SELECT]=enc[ENC_ALGORITHM]=enc[ENC_PRESETS]=enc[ENC_KNOB1]=1;
                panel_scan_knobs();
                assert(knob_total[0]==1 && active_city==city && selected_layer==layer &&
                       layer_variation[city][layer]==variant && vocal_focus);
            }else assert(page==PAGE_MIX_TOOLS);
            if(item<=MIX_STUDIO || item==MIX_TEST)tap_key(BTN_OCT_DOWN);
            assert(page==PAGE_MIX_TOOLS && mix_tool==item && vocal_focus && !mix_calibration);
            enc[ENC_SELECT]=1;panel_scan_knobs();
        }
        tap_key(BTN_OCT_DOWN);
        assert(page==PAGE_MIX && vocal_list() && groove_edits[active_city].bpm==bpm);
    }
    puts("All MIX.MENU entries, OCT- back, focus and eight SCOPE/LEVELS meters passed");
}


/* A new master is deliberately a reset, unlike resuming the same USB
 * transport after a session boundary. Internal clock reapplies the mask. */
static void test_clock_switch_resets_phase(void)
{
    panel_defaults();
    qa_source=1;qa_running=1;
    panel_set_layers(GROOVE_DRUMS);
    qa_ticks=9;qa_clock_count=51;qa_beat_count=3;qa_clock_seen=true;
    unsigned serial=qa_start_serial;
    panel_clock(1);
    assert(qa_source==2 && !qa_running && !groove_enabled &&
           !qa_ticks && !qa_clock_count && !qa_beat_count && !qa_clock_seen);
    assert(qa_start_serial==serial+1 && qa_ready_mask==GROOVE_DRUMS);
    qa_running=1;qa_ticks=4;qa_clock_count=20;qa_beat_count=20;qa_clock_seen=true;
    panel_clock(1);
    assert(!qa_source && !qa_running && groove_enabled==GROOVE_DRUMS &&
           !qa_ticks && !qa_clock_count && !qa_beat_count && !qa_clock_seen);
    assert(qa_start_serial==serial+2 && qa_ready_mask==GROOVE_DRUMS);
    panel_clock(1);
    assert(qa_source==1 && !qa_running && !groove_enabled &&
           !qa_ticks && !qa_clock_count && !qa_beat_count && !qa_clock_seen);
    assert(qa_start_serial==serial+3);
#if MDMA_BLE_INTEROP_LAB
    sample_capture_loop=true;
    qa_running=qa_clock_seen=1;qa_last_clock=fm1_ms;
    qa_external_bpm=125;
    for(unsigned i=0;i<3;i++){
        qa_measured_bpm=i==0?0:i==1?40:120;
        clear_armed=true;
        sample_apply(CREATIVE_CAPTURE);
        /* Without audio the eligible request reaches the source check. */
        assert(!strcmp(panel_event,i==0?"WAIT FOR MIDI TEMPO":i==1?"BAR NEEDS 60-240 BPM":"PLAY RADIO OR UDP FIRST"));
    }
    sample_capture_loop=false;qa_running=0;
    panel_clock_turn(1,true);
    assert(qa_source==2);
    preferences_saved.clock=2;
    panel_clock_turn(1,true);
    assert(qa_source==3 && !qa_running && !groove_enabled);
    assert(preferences_current().clock==2);
    page=PAGE_GLO;global_row=GLO_CLOCK;review();
    panel_clock_turn(1,true);
    assert(!qa_source && ble_clock_leader && !groove_enabled);
    assert(preferences_current().clock==2);
    review();
    panel_clock_turn(1,false);
    assert(!qa_source && !qa_running && !ble_clock_leader && !groove_enabled);
    puts("Master change USB/TRS/internal/USB: position resets and layer mask preserved; session-only BLE clock");
#else
    puts("Master change USB/TRS/internal/USB: position resets and layer mask preserved");
#endif
}

int main(void)
{
    panel_defaults();groove_publish();
    map_session_layers();
    for(unsigned i=0;i<3;i++){
        panel_skin=i;selected_layer=1;glo_shortcut();sample_layer();
        for(selected_layer=0;selected_layer<LAYER_COUNT;selected_layer++)tour();
    }
    selected_layer=1;
    wireless_shortcuts();
    switching();
    fx_menu_gesture();
    keyboard_and_midi();
    global_scope();
    test_scene_clock();
    city_sessions();
    classic_header();
    page=PAGE_HOME;vocal_focus=true;sample_focus=false;knob_bank=BANK_MIX;
    session_detail();press(BTN_REC);press(BTN_OCT_UP);
    press(BTN_FX);press(BTN_REC);press(BTN_SEQ);
    assert(!strcmp(vocal_draft,"A"));press(BTN_SEL);
    press(BTN_FX);release(BTN_FX);fm1_ms+=FX_DOUBLE_MS+1;panel_buttons(0,0);
    assert(vocal_list() && knob_bank==BANK_FX);review();
    unsigned voice_fx=post_controls[POST_VOCAL].fx[0],pitch=vocal_control[0];
    enc[ENC_KNOB1]=1;panel_scan_knobs();
    assert(post_controls[POST_VOCAL].fx[0]==voice_fx+1 && vocal_control[0]==pitch);
    enc[ENC_SELECT]=1;panel_scan_knobs();assert(sample_list());review();
    assert(panel_key(0)==0);
    page=PAGE_GLO;panel_set_layers(3);assert(!panel_key(0));
    assert(panel_key(26) && !qa_ready_mask);assert(panel_key(26) && qa_ready_mask==3);
    test_help_live_fx();
    test_deck_link();
    test_capture_transport();
    test_session_navigation();
    test_session_modulation();
    test_contour_return();
    test_list_session_alignment();
    all_city_reset_factory_skin();
    test_global_op11();
    test_mix_menu_back_and_meters();
    test_clock_switch_resets_phase();
    printf("%u panel and help frames, %u text collisions or out-of-bounds runs\n",frames,errors);
    return errors!=0;
}
