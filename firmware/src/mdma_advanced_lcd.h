/* SPDX-License-Identifier: GPL-3.0-only */
#include "mdma_network_lcd.h"
#include "mdma_battery.h"

static void advanced_strip_focus(unsigned row,unsigned knob,const char *name,int value,int low,int high,uint16_t ink)
{
    char digits[13];
    int y=49+40*row;
    reader_focus(knob,true);
    panel_row(y,35,false,ink);
    panel_text(16,y+15,1,ink,ALIGN_LEFT,name);
    if(value<0)digits[0]='-';
    panel_uint(digits+(value<0),value<0?-value:value);
    panel_text(222,y+15,1,C_WHITE,ALIGN_RIGHT,digits);
    reader_focus(knob,false);
    int width=206*(value-low)/(high-low);
    cv_rect(17,y+23,206,4,PANEL_DIM);
    if(width>0)cv_rect(17,y+23,width>206?206:width,4,ink);
    if(low<0)cv_rect(17-206*low/(high-low),y+21,1,8,C_WHITE);
}

static void advanced_strip(unsigned k,const char *name,int value,int low,int high,uint16_t ink)
{
    advanced_strip_focus(k,k,name,value,low,high,ink);
}

enum { RADIO_VU_X=135,RADIO_VU_W=55,RADIO_VU_H=6 };
static unsigned radio_vu_width;
static int radio_vu_y;

static unsigned radio_meter_width(void)
{
    if(!hub_active() || !mdma_radio_level)return 0;
    unsigned width=mdma_radio_peak*RADIO_VU_W/16384u;
    return width>RADIO_VU_W?RADIO_VU_W:width;
}

static uint16_t radio_meter_ink(uint16_t ink)
{
    return panel_skin==SKIN_CLASSIC?C_WHITE:ink;
}

static void radio_live_meter(void)
{
    if(radio_screen || !hub_active())return;
    unsigned next=radio_meter_width();
    if(mdma_radio_level && next+4<radio_vu_width)next=radio_vu_width-4;
    if(next==radio_vu_width)return;
    radio_vu_width=next;
    cv_begin(RADIO_VU_W,RADIO_VU_H,PANEL_DIM);
    if(next)cv_rect(0,0,next,RADIO_VU_H,radio_meter_ink(panel_city_colour(active_city)));
    panel_blit(RADIO_VU_X,radio_vu_y);
}

static void radio_level_line(int y,uint16_t ink)
{
    char level[5];
    panel_uint(level,mdma_radio_level);
    unsigned n=panel_text_length(level);
    level[n]='%';level[n+1]=0;
    panel_text(15,y,1,ink,ALIGN_LEFT,"KNOB1  RADIO VOLUME");
    radio_vu_width=radio_meter_width();
    radio_vu_y=y-6;
    cv_rect(RADIO_VU_X,radio_vu_y,RADIO_VU_W,RADIO_VU_H,PANEL_DIM);
    if(radio_vu_width)cv_rect(RADIO_VU_X,radio_vu_y,radio_vu_width,RADIO_VU_H,radio_meter_ink(ink));
    panel_text(225,y,1,C_WHITE,ALIGN_RIGHT,level);
}

static void radio_search_draw(uint16_t ink)
{
    if(radio_screen==RADIO_KEYBOARD){
        char key[2]={' ',0};
        panel_text(120,58,1,ink,ALIGN_CENTER,"SEARCH STATIONS");
        panel_row(69,28,true,ink);
        panel_text(120,87,1,C_WHITE,ALIGN_CENTER,radio_len?radio_text:"TYPE A STATION NAME");
        key[0]=radio_key<RADIO_KEY_DONE?radio_chars[radio_key]:' ';
        panel_text(120,119,1,ink,ALIGN_CENTER,radio_key==RADIO_KEY_DONE?"SEARCH":
                   radio_key==RADIO_KEY_DEL?"DELETE":key[0]==' '?"SPACE":key);
        panel_text(120,151,1,PANEL_OFF,ALIGN_CENTER,"SELECT CHARACTER   OCT+ INSERT");
        panel_text(120,175,1,PANEL_OFF,ALIGN_CENTER,"ENV DELETE   REC CLEAR");
        panel_hint(panel_event?panel_event:"SEL SEARCH    OCT- BACK",PANEL_OFF);
        return;
    }
    unsigned count=hub_search_count(),total=hub_search_total(),status=hub_search_status();
    if(status!=HUB_SEARCH_READY || !count){
        panel_text(120,88,1,ink,ALIGN_CENTER,!hub_connected()?"BROWSER DISCONNECTED":
                   status==HUB_SEARCH_WAIT?"SEARCHING...":
                   status==HUB_SEARCH_READY?"0 FOUND":"DIRECTORY UNAVAILABLE");
        panel_hint("OCT- BACK TO SEARCH",PANEL_OFF);
        return;
    }
    char summary[24];
    panel_uint(summary,total);
    unsigned end=panel_text_length(summary);
    const char *found=total==count?" FOUND":" FOUND / ";
    for(;*found;found++)summary[end++]=*found;
    summary[end]=0;
    if(total!=count){
        panel_uint(summary+end,count);
        end=panel_text_length(summary);
        const char *visible=" VISIBLE";
        for(;*visible;visible++)summary[end++]=*visible;
        summary[end]=0;
    }
    panel_text(120,52,1,ink,ALIGN_CENTER,summary);
    for(unsigned i=0;i<count;i++){
        int y=62+24*i;
        panel_row(y,20,i==radio_row,ink);
        panel_text(16,y+13,1,i==radio_row?ink:C_WHITE,ALIGN_LEFT,hub_search_label(i));
    }
    panel_hint("SELECT STATION   OCT+ PLAY   OCT- BACK",PANEL_OFF);
}

static void panel_radio(uint16_t ink)
{
    static const char *const choices[HUB_COUNT+1]={
        "BROWSER","NIGHTRIDE","FIP","FIP ELECTRO","STOP AUDIO","FIP JAZZ","FIP GROOVE","CHILLSYNTH","RMF FM","DATAWAVE","ALLOW BACKUP","SEARCH STATIONS"
    };
    panel_header("RADIO",ink);
#ifdef MDMA_NATIVE_UI_LAB
    if(native_radio_ui.mode){
        const char *const phase[]={"STOPPED","ROUTING","AUTHENTICATING","REQUESTING","BUFFERING","PCM QUEUED","DRAINING","ENDED","FAILED"};
        unsigned state=mdma_native_ui_phase(),choice=mdma_native_ui_choice_at(native_radio_ui.index);
        const char *label=mdma_native_lab_label(choice);
        const char *status=mdma_native_ui_retry_pending()?"RETRY WAIT":state<=NSD_FAILED?phase[state]:"UNAVAILABLE";
        panel_text(120,55,1,ink,ALIGN_CENTER,"NATIVE RADIO LAB");
        panel_row(68,42,true,ink);
        panel_text(120,94,2,C_WHITE,ALIGN_CENTER,label?label:"NO STATION");
        panel_text(120,128,1,ink,ALIGN_CENTER,status);
        const char *playing=mdma_native_lab_label(mdma_native_ui_current());
        if(mdma_native_ui_running()&&playing)panel_text(120,144,1,C_WHITE,ALIGN_CENTER,playing);
        else if(state==NSD_FAILED){
            const char *reason=mdma_native_ui_reason();
            if(reason)panel_text(120,144,1,C_WHITE,ALIGN_CENTER,reason);
        }
        panel_text(120,161,1,ink,ALIGN_CENTER,mdma_native_ui_retry_on()?"SEL RETRY ON":"SEL RETRY OFF");
        panel_text(120,177,1,PANEL_OFF,ALIGN_CENTER,net.state!=NET_CONNECTED?"OCT+ OPEN WI-FI":
                   mdma_native_ui_ready()?"SELECT STATION   OCT+ PLAY":"QUALIFIED LAB TRUST REQUIRED");
        radio_level_line(194,ink);
        panel_hint(panel_event?panel_event:"ENV STOP   LFO BROWSER   OCT- BACK",PANEL_OFF);
        return;
    }
#endif
    if(radio_screen){radio_search_draw(ink);return;}
    if(!hub_active()){
        bool ready=net.state==NET_CONNECTED && net.ip;
        panel_row(57,64,true,ink);
        panel_text(120,81,1,C_WHITE,ALIGN_CENTER,"PHONE OR COMPUTER");
        panel_text(120,104,1,ink,ALIGN_CENTER,ready?"OCT+ START RADIO":"OCT+ OPEN WI-FI");
        panel_text(120,149,1,C_WHITE,ALIGN_CENTER,"USE THE SAME PRIVATE NETWORK");
        panel_text(120,172,1,PANEL_OFF,ALIGN_CENTER,"KEEP THE BROWSER OPEN FOR AUDIO");
        radio_level_line(194,ink);
#ifdef MDMA_NATIVE_UI_LAB
        panel_hint(panel_event?panel_event:"LFO NATIVE LAB   OCT- BACK",panel_event?ALERT:PANEL_OFF);
#else
        panel_hint(panel_event?panel_event:"OCT- BACK",panel_event?ALERT:PANEL_OFF);
#endif
        return;
    }
    char url[24]="http://";
    network_address(url+7);
    panel_text(120,55,1,ink,ALIGN_CENTER,hub_connected()?"BROWSER CONNECTED":"OPEN IN YOUR BROWSER");
    panel_row(63,46,false,ink);
    panel_text(120,80,1,C_WHITE,ALIGN_CENTER,url);
    panel_text(111,99,1,PANEL_OFF,ALIGN_RIGHT,"CODE");
    panel_text(120,99,1,C_WHITE,ALIGN_LEFT,hub_code());
    panel_text(120,127,1,ink,ALIGN_CENTER,hub_paused()?"PAUSED":net.audio==2?"PLAYING":net.audio==3?"BUFFERING":net.audio?"BUFFERING":
               hub_connected()?"PRESS PLAY IN BROWSER":"WAITING FOR BROWSER");
    panel_text(120,145,1,C_WHITE,ALIGN_CENTER,hub_title());
    panel_row(157,25,true,ink);
    panel_text(120,173,1,ink,ALIGN_CENTER,choices[radio_choice]);
    radio_level_line(193,ink);
    panel_text(120,207,1,PANEL_OFF,ALIGN_CENTER,radio_choice==HUB_BACKUP?"OCT+ ALLOW ONCE FOR 30 SECONDS":"SELECT STATION    OCT+ CHOOSE");
    panel_hint(panel_event?panel_event:"REC CAPTURE   ENV CLOSE   OCT- BACK",PANEL_OFF);
}

static const char *const flow_names[]={"OFF","WALK","RANDOM"};
#include "mdma_sample_lcd.h"
static void panel_scenes(uint16_t ink)
{
    static const char *const gen[]={"BARS","CHANCE %","SCENES","SEED"};
    unsigned current=flow_mode;
    panel_header("SCENES",ink);
    panel_row(43,30,true,ink);
    panel_text(15,62,1,C_WHITE,ALIGN_LEFT,"SELECT");
    panel_text(222,62,1,ink,ALIGN_RIGHT,flow_names[scene_choice]);
    panel_text(15,89,1,PANEL_OFF,ALIGN_LEFT,qa_source==1?"USB CLOCK":qa_source?"TRS CLOCK":"INTERNAL");
    panel_text(222,89,1,ink,ALIGN_RIGHT,flow_names[current]);
    for(unsigned k=0;k<4;k++){
        int y=98+28*k;
        unsigned value=flow_controls[k];
        unsigned lo=flow_low[k],hi=flow_high[k];
        char number[12];
        panel_uint(number,value);
        reader_focus(k,true);
        panel_row(y,24,false,ink);
        panel_text(14,y+12,1,C_WHITE,ALIGN_LEFT,gen[k]);
        panel_text(225,y+12,1,ink,ALIGN_RIGHT,number);
        reader_focus(k,false);
        cv_rect(15,y+17,208,3,PANEL_DIM);
        int width=208*(value-lo)/(hi-lo);
        if(width)cv_rect(15,y+17,width,3,ink);
    }
    panel_hint(panel_event?panel_event:"K1-4 LIVE   OCT+ APPLY MODE   OCT- BACK",PANEL_OFF);
}

#include "mdma_monitor_lcd.h"

static void panel_battery(uint16_t ink)
{
    static const char *const states[]={"NOT AVAILABLE","ON BATTERY","USB POWER","CHARGING","CHARGE FULL"};
    char percent[8]="--";
    if(battery_percent>=0)memcpy(panel_uint(percent,battery_percent),"%",2);
    panel_header("BATTERY",ink);
    panel_row(49,57,true,ink);
    panel_text(16,68,1,ink,ALIGN_LEFT,"ESTIMATED LEVEL");
    panel_text(221,75,2,C_WHITE,ALIGN_RIGHT,percent);
    cv_rect(16,91,206,4,PANEL_DIM);
    if(battery_percent>0)cv_rect(16,91,206*battery_percent/100,4,ink);
    panel_row(120,42,false,ink);
    panel_text(16,139,1,ink,ALIGN_LEFT,"POWER");
    panel_text(220,139,1,C_WHITE,ALIGN_RIGHT,states[battery_supply]);
    panel_text(120,181,1,PANEL_OFF,ALIGN_CENTER,battery_supply==BAT_USB?
        "CHARGE NOT REPORTED":"LEVEL IS AN ESTIMATE");
    panel_hint("OCT- BACK",PANEL_OFF);
}

static const char *advanced_name(unsigned row)
{
    static const char *const names[ADV_COUNT]={
        [ADV_BT]="BLUETOOTH",[ADV_WIFI]="WI-FI",[ADV_RADIO]="RADIO",[ADV_USB]="USB AUDIO",
        [ADV_MIXER]="MIXER",[ADV_FX]="FX",[ADV_EQ]="EQ",
        [ADV_DYNAMICS]="DYNAMICS",[ADV_MIDI]="MIDI",[ADV_VISUAL]="METERS",
        [ADV_SAMPLER]="SAMPLER",[ADV_SCENES]="SCENES",[ADV_MONITOR]="MIDI MONITOR",
        [ADV_CITY_SOUND]="SOUND",[ADV_CITY_TEMPO]="TEMPO",[ADV_BATTERY]="BATTERY",[ADV_FACTORY]="FACTORY RESET"
    };
    return names[row];
}
static const char *advanced_heading(void)
{
    return advanced_row==ADV_FACTORY?"RESET":advanced_row==ADV_BT?"BT":advanced_row==ADV_USB?"USB":advanced_name(advanced_row);
}

static void panel_advanced(void)
{
    const uint16_t ink=panel_city_colour(active_city);
    if(!advanced_detail){
        panel_header(advanced_fx_menu?"TOOLS":"ADVANCED",ink);
        static const char *const titles[ADV_COUNT]={
            [ADV_BT]="CONNECTIONS",[ADV_DYNAMICS]="PERFORMANCE",[ADV_MIDI]="MIDI",[ADV_BATTERY]="DEVICE",[ADV_FACTORY]="MAINTENANCE",
            [ADV_CITY_TEMPO]="CITY CONTROLS",[ADV_MIXER]="LAYER MIX",[ADV_SAMPLER]="CAPTURE AND METERS"
        };
        /* SELECT changes a shared strip. Meters also show the synth bus. */
        char layer[16]="LAYER ",meters[16]={0},tempo[9];
        memcpy(panel_uint(tempo,groove_edits[active_city].bpm)," BPM",5);
        const char *name=router_name();
        unsigned n=panel_text_length(name);
        memcpy(layer+6,name,n+1);
        memcpy(meters,name,n);
        memcpy(meters+n," + MIX",7);
        const char *const values[ADV_COUNT]={
            [ADV_BT]=bt_status(),[ADV_WIFI]=net.state==NET_CONNECTED?"CONNECTED":net.active?"ON":"OFF",
            [ADV_RADIO]=hub_active()?hub_connected()?"LINKED":"OPEN":"OFF",
            [ADV_USB]=mdma_usb_status(),[ADV_MIXER]=layer,[ADV_FX]=layer,[ADV_EQ]=layer,
            [ADV_DYNAMICS]="DUCKING",[ADV_MIDI]="LEARN",[ADV_VISUAL]=meters,
            [ADV_SAMPLER]=creative_state()==CREATIVE_LIVE?(creative_ready()?"STOPPED":"EMPTY"):sample_names[creative_state()],[ADV_SCENES]=flow_names[flow_mode],[ADV_MONITOR]="INPUT",
            [ADV_CITY_SOUND]=layer,[ADV_CITY_TEMPO]=tempo,[ADV_BATTERY]="STATUS",[ADV_FACTORY]="REVIEW"
        };
        const uint8_t *rows=advanced_menu_rows();
        const unsigned count=advanced_menu_count();
        const char *items[sizeof advanced_global_rows],*details[sizeof advanced_global_rows],
                   *groups[sizeof advanced_global_rows];
        for(unsigned i=0;i<count;i++){
            items[i]=advanced_name(rows[i]);
            details[i]=values[rows[i]];
            groups[i]=titles[rows[i]];
        }
        panel_settings(items,details,groups,advanced_menu_index(),count,ink,false);
        panel_hint(panel_event?panel_event:"PRESETS CITY   OCT+ OPEN   OCT- BACK",panel_event?ink:PANEL_OFF);
        return;
    }
    if(advanced_row==ADV_FACTORY){
        panel_header("RESET",ALERT);
        panel_row(67,132,true,ALERT);
        panel_text(120,96,2,ALERT,ALIGN_CENTER,"FACTORY RESET?");
        panel_text(120,122,1,C_WHITE,ALIGN_CENTER,"ERASE ALL MDMA USER DATA");
        panel_text(120,143,1,PANEL_OFF,ALIGN_CENTER,"KEEP POWER ON UNTIL RESTART");
        panel_hint("SEL ERASE   OCT- CANCEL",PANEL_OFF);
        return;
    }
    if(advanced_row==ADV_CITY_SOUND){
        static const char *const names[]={"BASS MODE","LEAD MODE","LAYER EDIT"};
        static const char *const groups[]={"CITY VOICES",0,0};
        const char *const values[]={city_bass_alien[active_city]?"ALIEN":"HOLD",
            city_lead_alien[active_city]?"ALIEN":"HOLD","OCT+"};
        panel_header("SOUND",ink);
        panel_settings(names,values,groups,city_sound_row,SOUND_COUNT,ink,false);
        panel_hint(city_sound_row==SOUND_EDIT?"OCT+ EDIT LAYER   OCT- BACK":
                   "ALGORITHM MODE   PRESETS CITY   OCT-",PANEL_OFF);
        return;
    }
    if(advanced_row==ADV_CITY_TEMPO){
        panel_header("TEMPO",ink);
        reader_focus(0,true);
        panel_row(49,35,false,ink);
        panel_text(16,64,1,ink,ALIGN_LEFT,"BPM RELEASE");
        panel_text(222,64,1,C_WHITE,ALIGN_RIGHT,tempo_manual[active_city]?"MANUAL":"AUTO");
        reader_focus(0,false);
        advanced_strip(1,"CITY BPM",groove_edits[active_city].bpm,60,240,ink);
        advanced_strip(2,"SWING %",city_swing[active_city],0,40,ink);
        panel_text(120,188,1,PANEL_OFF,ALIGN_CENTER,qa_source?
                   "ACTIVE TEMPO FOLLOWS EXTERNAL CLOCK":"INTERNAL CLOCK");
        panel_hint("K1 RELEASE   K2 BPM   K3 SWING",PANEL_OFF);
        return;
    }
    if(advanced_row==ADV_MONITOR){panel_monitor(ink);return;}
    if(advanced_row==ADV_BATTERY){panel_battery(ink);return;}
    if(advanced_row==ADV_SAMPLER || advanced_row==ADV_SCENES){
        if(advanced_row==ADV_SAMPLER)panel_sample(list_ink(LAYER_COUNT+POST_SAMPLE));else panel_scenes(ink);
        return;
    }
    if(advanced_row==ADV_WIFI){network_draw();return;}
    if(advanced_row==ADV_RADIO){panel_radio(ink);return;}
    /* The full names remain in the menu and the detail card. */
    panel_header(advanced_heading(),ink);
    if(advanced_row==ADV_BT || advanced_row==ADV_USB){
        bool bt=advanced_row==ADV_BT;
        panel_row(53,56,true,ink);
        panel_text(120,71,1,PANEL_OFF,ALIGN_CENTER,!bt?"USB AUDIO":bt_role==BT_MIDI?"BLE MIDI IN":bt_role==BT_HEADPHONES?"HEADPHONES OUT":"BLUETOOTH AUDIO IN");
        panel_text(120,94,1,C_WHITE,ALIGN_CENTER,bt?bt_status():mdma_usb_status());
        if(bt && bt_role!=BT_RECEIVE){
            bool midi=bt_role==BT_MIDI;
            bool on=midi?mdma_ble_enabled():mdma_source_busy();
            char name[17];
            bool found=!midi && on && mdma_source_found(bt_pick,name);
            panel_text(120,128,1,ink,ALIGN_CENTER,!on?"SELECT MODE":midi?"MIDI NOTES AND CC":found?"SELECT DEVICE":"HEADPHONE AUDIO");
            if(found)panel_text(120,153,1,C_WHITE,ALIGN_CENTER,name);
            panel_text(120,182,1,PANEL_OFF,ALIGN_CENTER,midi?(on?"CONNECT FROM HOST":"OCT+ ENABLE"):(!on?"OCT+ SCAN":found?"OCT+ CONNECT":"ENV STOP"));
            panel_hint(panel_event?panel_event:"ENV DISABLE    OCT- BACK",panel_event?ALERT:PANEL_OFF);
        }else if(bt){
            char countdown[24]="PAIRING ";
            if(mdma_bt_pairing())memcpy(panel_uint(countdown+8,mdma_bt_seconds()),"S  OCT+ STOP",13);
            panel_text(120,123,1,ink,ALIGN_CENTER,mdma_bt_busy() && !mdma_bt_enabled()?"WAIT FOR RADIO":!mdma_bt_enabled()?"SELECT MODE    OCT+ ENABLE":
                mdma_bt_connected()?"AUDIO LINK ACTIVE":mdma_bt_pairing()?countdown:"OCT+ PAIR FOR 60 SECONDS");
            panel_text(120,143,1,PANEL_OFF,ALIGN_CENTER,"PAIRED THIS SESSION");
            unsigned found=0;
            for(unsigned i=0;i<4;i++){
                char id[5];
                if(!mdma_bt_device(i,id))break;
                panel_row(151+14*i,13,false,ink);
                panel_text(20,161+14*i,1,PANEL_OFF,ALIGN_LEFT,"AUDIO SOURCE");
                panel_text(218,161+14*i,1,C_WHITE,ALIGN_RIGHT,id);
                ++found;
            }
            if(!found)panel_text(120,171,1,C_WHITE,ALIGN_CENTER,"NONE");
            panel_hint(panel_event?panel_event:"ENV DISABLE    OCT- BACK",panel_event?ALERT:PANEL_OFF);
        }else{
            reader_focus(2,true);
            panel_text(120,120,1,PANEL_OFF,ALIGN_CENTER,
                deck_link.lost?"LINK LOST / K3 LEFT":deck_link.armed?"K3 DECK B MIDI ARMED":"K3 ARM DECK B MIDI");
            reader_focus(2,false);
            if(deck_link.armed || deck_link.lost){
                reader_focus(0,true);
                panel_row(129,35,false,ink);
                panel_text(120,144,1,ink,ALIGN_CENTER,deck_link.lost?"K1 LOCKED":"K1 DECK B GAIN / MIDI");
                panel_text(120,157,1,PANEL_OFF,ALIGN_CENTER,"LOCAL MONITOR LEVEL HELD");
                reader_focus(0,false);
            }else advanced_strip_focus(2,0,"PLAYBACK %",mdma_usb_level,0,100,ink);
            reader_focus(1,true);
            panel_row(169,35,false,ink);
            panel_text(16,190,1,ink,ALIGN_LEFT,"USB RECORD");
            panel_text(222,190,1,C_WHITE,ALIGN_RIGHT,capture_names[capture_source]);
            reader_focus(1,false);
            panel_hint("K1 GAIN  K2 RECORD  K3 ARM  OCT-",PANEL_OFF);
        }
        return;
    }
    bool layer=advanced_row!=ADV_DYNAMICS;
    uint16_t accent=layer?list_ink(router_layer()):ink;
    const char *context=layer?router_name():"DUCKING";
    char session_label[16];
    if(layer && router_extra){
        const char *mode=router_extra==1?
            (creative_state()==CREATIVE_CAPTURE?(creative_bar_waiting()?"WAIT":"REC"):
             !creative_ready()?"EMPTY":sample_playback_label()):
            vocal_modes[vocal_mode];
        unsigned n=panel_text_length(context);
        memcpy(session_label,context,n);
        session_label[n++]=' ';
        memcpy(session_label+n,mode,panel_text_length(mode)+1);
        context=session_label;
    }
    panel_context(context,accent);
    if(advanced_row==ADV_FX){
        for(unsigned k=0;k<4;k++){
            int y=44+41*k;
            char knob[]="KNOB 1",number[5];
            knob[5]+=(char)k;
            unsigned value=router_value(ADV_FX,k);
            panel_uint(number,value);
            reader_focus(k,true);
            panel_row(y,38,false,accent);
            panel_text(15,y+11,1,accent,ALIGN_LEFT,knob);
            panel_text(15,y+22,1,C_WHITE,ALIGN_LEFT,router_label(ADV_FX,k));
            panel_text(225,y+20,2,C_WHITE,ALIGN_RIGHT,number);
            cv_rect(14,y+27,211,5,PANEL_DIM);
            cv_rect(14,y+27,(211*value+63)/127,5,accent);
            reader_focus(k,false);
        }
    }else for(unsigned k=0;k<4;k++)
        advanced_strip(k,advanced_row==ADV_VISUAL && !k?router_name():router_label(advanced_row,k),router_value(advanced_row,k),
                       router_min(advanced_row,k),router_max(advanced_row,k),accent);
    if(advanced_row==ADV_FX){
        char hint[40];
        const char *scene=scene_names[fx_scene()];
        const char *suffix=scene_effects(router_layer())?"   AUTO   ENV CLEAR   OCT-":"   REC STORE FX   OCT- BACK";
        unsigned n=panel_text_length(scene);
        memcpy(hint,scene,n);
        memcpy(hint+n,suffix,panel_text_length(suffix)+1);
        panel_hint_lines("SELECT / ALGORITHM LAYER",hint,accent);
        return;
    }
    panel_hint(layer?(advanced_row==ADV_VISUAL?"SELECT LAYER  PRESETS CITY  OCT-":
        "SELECT / ALGORITHM LAYER  OCT-"):"KNOBS 1 TO 4  OCT- BACK",PANEL_OFF);
}
