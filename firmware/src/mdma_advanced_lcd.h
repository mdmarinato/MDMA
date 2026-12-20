/* SPDX-License-Identifier: GPL-3.0-only */
#include "mdma_network_lcd.h"

static void advanced_strip(unsigned k,const char *name,int value,int low,int high,uint16_t ink)
{
    char digits[13];
    int y=49+40*k;
    panel_row(y,35,false,ink);
    panel_text(16,y+15,1,ink,ALIGN_LEFT,name);
    if(value<0)digits[0]='-';
    panel_uint(digits+(value<0),value<0?-value:value);
    panel_text(222,y+15,1,C_WHITE,ALIGN_RIGHT,digits);
    int width=206*(value-low)/(high-low);
    cv_rect(17,y+23,206,4,PANEL_DIM);
    if(width>0)cv_rect(17,y+23,width>206?206:width,4,ink);
    if(low<0)cv_rect(17-206*low/(high-low),y+21,1,8,C_WHITE);
}

static void panel_advanced(void)
{
    static const char *const names[ADV_COUNT]={
        [ADV_BT]="BLUETOOTH",[ADV_WIFI]="WI-FI",[ADV_USB]="USB AUDIO",
        [ADV_MIXER]="MIXER",[ADV_FX]="FX",[ADV_EQ]="EQ",
        [ADV_DYNAMICS]="DYNAMICS",[ADV_MIDI]="MIDI",[ADV_VISUAL]="METERS"
    };
    const uint16_t ink=panel_city_colour(active_city);
    if(!advanced_detail){
        panel_header("ADVANCED",ink);
        static const char *const titles[ADV_COUNT]={
            [ADV_BT]="CONNECTIONS",[ADV_MIXER]="SOUND",[ADV_MIDI]="PERFORMANCE"
        };
        const char *layer=layer_label[selected_layer];
        const char *const values[ADV_COUNT]={
            [ADV_BT]=mdma_bt_status(),[ADV_WIFI]=net.state==NET_CONNECTED?"CONNECTED":net.active?"ON":"OFF",
            [ADV_USB]=mdma_usb_status(),[ADV_MIXER]=layer,[ADV_FX]=layer,[ADV_EQ]=layer,
            [ADV_DYNAMICS]="MASTER",[ADV_MIDI]="LEARN",[ADV_VISUAL]=layer
        };
        panel_settings(names,values,titles,advanced_row,ADV_COUNT,ink,false);
        panel_hint("TURN SELECT   OCT+ OPEN   OCT- BACK",PANEL_OFF);
        return;
    }
    if(advanced_row==ADV_WIFI){network_draw();return;}
    panel_header(advanced_row==ADV_BT?"BT AUDIO":names[advanced_row],ink);
    if(advanced_row==ADV_BT || advanced_row==ADV_USB){
        bool bt=advanced_row==ADV_BT;
        panel_row(53,56,true,ink);
        panel_text(120,71,1,PANEL_OFF,ALIGN_CENTER,bt?"BLUETOOTH AUDIO":"USB AUDIO");
        panel_text(120,94,1,C_WHITE,ALIGN_CENTER,bt?mdma_bt_status():mdma_usb_status());
        if(bt){
            panel_text(120,123,1,ink,ALIGN_CENTER,!mdma_bt_enabled()?"OCT+ ENABLE":
                mdma_bt_connected()?"AUDIO LINK ACTIVE":mdma_bt_pairing()?"OCT+ STOP PAIRING":"OCT+ PAIR FOR 60 SECONDS");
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
            advanced_strip(2,"PLAYBACK %",mdma_usb_level,0,100,ink);
            panel_row(169,35,false,ink);
            panel_text(16,190,1,ink,ALIGN_LEFT,"USB RECORD");
            panel_text(222,190,1,C_WHITE,ALIGN_RIGHT,capture_names[capture_source]);
            panel_hint("K1 PLAYBACK  K2 RECORD  OCT- BACK",PANEL_OFF);
        }
        return;
    }
    bool layer=advanced_row!=ADV_DYNAMICS;
    uint16_t accent=layer?layer_ink[selected_layer]:ink;
    panel_context(layer?layer_label[selected_layer]:"MASTER",accent);
    for(unsigned k=0;k<4;k++)
        advanced_strip(k,router_label(advanced_row,k),router_value(advanced_row,k),
                       router_min(advanced_row,k),router_max(advanced_row,k),accent);
    panel_hint(advanced_row==ADV_VISUAL?"SELECT LAYER    OCT- BACK":
               layer?"SELECT LAYER  ALGORITHM CITY  OCT-":"ALGORITHM CITY   KNOBS 1-4   OCT-",PANEL_OFF);
}
