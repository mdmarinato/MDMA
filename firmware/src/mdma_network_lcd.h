/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
static const char *network_status(void)
{
    static const char *const status[]={"OFF","STARTING","READY","JOINING","GETTING IP","CONNECTED","FAILED"};
    if(net.notice)return net.notice;
    if(net.scan)return "SCANNING";
    if(net.save<0)return "SAVE FAILED";
    if(hub_active())return hub_connected()?"RADIO CONNECTED":"RADIO LOGIN OPEN";
    if(net.audio)return net.audio==2?"UDP PLAYING":net.audio==3?"BUFFERING":"WAITING FOR UDP SENDER";
#if MDMA_NETWORK
    if(net.state==NET_FAILED || net.state==NET_ADDRESS){
        const char *why=plat_wifi_why();
        if(why && *why)return why;
    }
#endif
    if(net.save>0){
#if MDMA_RADIO
        if(mdma_bt_pairing() || mdma_bt_connected() || mdma_ble_connected())return "SAVE AFTER BLUETOOTH DISCONNECT";
#endif
        return "SAVE PENDING";
    }
    return (unsigned)net.state<=NET_FAILED?status[net.state]:"UNAVAILABLE";
}
static void network_address(char *p)
{
    for(int i=3;i>=0;--i){
        p=panel_uint(p,(net.ip>>(8*i))&255u);
        if(i)*p++='.';
    }
}
static void network_draw(void)
{
    const uint16_t ink=panel_city_colour(active_city);
    panel_header("WI-FI",ink);
    if(net.screen==NET_WEB){
        char link[24]="http://";
        network_address(link+7);
        panel_text(120,57,1,ink,ALIGN_CENTER,"RADIO LOGIN");
        panel_row(69,83,true,ink);
        panel_text(120,88,1,C_WHITE,ALIGN_CENTER,link);
        panel_text(120,109,1,PANEL_OFF,ALIGN_CENTER,"BROWSER CODE");
        panel_text(120,137,2,ink,ALIGN_CENTER,hub_code());
        panel_text(120,174,1,C_WHITE,ALIGN_CENTER,hub_connected()?"BROWSER CONNECTED":"OPEN ON THE SAME WI-FI");
        panel_text(120,195,1,PANEL_OFF,ALIGN_CENTER,"OCT- KEEPS THE PAGE OPEN");
        panel_hint("ENV CLOSE PAGE    OCT- BACK",PANEL_OFF);
        return;
    }
    panel_text(120,55,1,ink,ALIGN_CENTER,network_status());
    if(net.screen==NET_NAME || net.screen==NET_PASS){
        bool name=net.screen==NET_NAME;
        char text[31],length[4],c[2]={0};
        unsigned len=net.len<sizeof net.input?net.len:0;
        unsigned n=len>30?30:len;
        for(unsigned i=0;i<n;++i)text[i]=name?net.input[len-n+i]:'*';
        text[n]=0;
        panel_text(120,76,1,C_WHITE,ALIGN_CENTER,name?"NETWORK NAME":net.ssid);
        panel_row(86,24,false,ink);
        panel_text(15,102,1,C_WHITE,ALIGN_LEFT,text);
        panel_uint(length,len);
        panel_text(222,102,1,ink,ALIGN_RIGHT,length);
        panel_row(119,37,true,ink);
        if(net.key<NET_DONE)c[0]=network_chars[net.key];
        const char *choice=net.key==NET_DEL?"DELETE":net.key==NET_DONE?"DONE":
            c[0]==' '?"SPACE":c[0]=='^'?"CARET":c[0]=='~'?"TILDE":c[0]==96?"BACKTICK":
            c[0]=='@'?"AT":c;
        panel_text(120,143,2,C_WHITE,ALIGN_CENTER,choice);
        panel_text(120,177,1,PANEL_OFF,ALIGN_CENTER,name?"NAME 1 TO 32":"PASSWORD 8 TO 63");
        panel_text(120,197,1,ink,ALIGN_CENTER,"TURN SELECT FOR LETTERS AND DONE");
        panel_hint("OCT+ CHOOSE    OCT- CANCEL",PANEL_OFF);
    }else if(net.screen==NET_FORGET || net.screen==NET_ACTION){
        panel_text(120,80,1,C_WHITE,ALIGN_CENTER,net.ssid);
        if(net.screen==NET_FORGET){
            panel_text(120,134,1,ink,ALIGN_CENTER,"FORGET THIS NETWORK?");
            panel_hint("OCT+ FORGET    OCT- CANCEL",PANEL_OFF);
        }else{
            const char *const actions[]={"JOIN","EDIT PASSWORD","FORGET"};
            for(unsigned i=0;i<3;++i){
                panel_row(97+34*i,30,i==net.key,ink);
                panel_text(120,116+34*i,1,i==net.key?ink:C_WHITE,ALIGN_CENTER,actions[i]);
            }
            panel_hint("OCT+ CHOOSE    OCT- BACK",PANEL_OFF);
        }
    }else{
        char ip[16];
        network_address(ip);
        panel_text(14,73,1,C_WHITE,ALIGN_LEFT,net.ip?ip:"2.4 GHZ / WPA2");
        if(hub_active())panel_text(222,73,1,ink,ALIGN_RIGHT,"WEB");
        else if(net.audio)panel_text(222,73,1,ink,ALIGN_RIGHT,"UDP 49152");
        const unsigned first=net.row>5?net.row-5:0;
        for(unsigned k=first;k<network_choices() && k<first+6;++k){
            bool selected=net.row==k;
            unsigned y=82+21*(k-first);
            const char *label;
            panel_row(y,19,selected,ink);
            if(k==0)label=net.ip?"DISCONNECT AND SCAN":"SCAN NETWORKS";
            else if(k==1)label="ENTER NETWORK NAME";
            else if(k==2)label=net.active?"TURN WI-FI OFF":"TURN WI-FI ON";
            else if(k==NET_WEB_ROW && net.state==NET_CONNECTED)label=hub_active()?"SHOW RADIO LOGIN":"OPEN RADIO LOGIN";
            else if(k==NET_UDP_ROW && net.state==NET_CONNECTED)label=!hub_active() && net.audio?"STOP UDP AUDIO":"UDP AUDIO FROM COMPUTER";
            else {
                unsigned i=k-network_first_ssid();
                label=net.items[i].ssid;
                if(net.items[i].slot>=0)panel_text(222,y+13,1,ink,ALIGN_RIGHT,"+");
            }
            panel_text(15,y+13,1,selected?ink:C_WHITE,ALIGN_LEFT,label);
        }
        panel_hint(net.state==NET_CONNECTED && net.row==NET_WEB_ROW?"OCT+ SHOW LINK AND CODE":
                   net.state==NET_CONNECTED && net.row==NET_UDP_ROW?hub_active()?"CLOSE RADIO WITH ENV FIRST":"SEND WITH FFMPEG TO PORT 49152":
                   "TURN SELECT   OCT+ OPEN   OCT- BACK",PANEL_OFF);
    }
}
