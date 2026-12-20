/* SPDX-License-Identifier: GPL-3.0-only */
/* Host harness for the actual panel, credential handling and PCM consumer.
 * The radio and LCD are test doubles. No network or real key is used. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
enum { B_HOME,B_GLO,B_SEL,B_EDIT,B_PLAY,B_SAVE,B_OCTUP,B_OCTDN,EN_SELECT };
enum { WIFI_OFF,WIFI_STARTING,WIFI_ON,WIFI_JOINING,WIFI_ADDRESS,WIFI_CONNECTED,
       WIFI_FAILED,WIFI_STEP_FAIL,WIFI_MODE_MAN,PLAT_WIFI_SEC_PSK };
struct plat_wifi_ap { unsigned sec,ssid_len; uint8_t ssid[33]; };
static unsigned now_ms, connected, enrolled, port_open, lock_depth, bad_text;
static int write_failed, port_busy;
static int mdma_wifi_storage_error(void){return write_failed;}
static int plat_wifi_state(void){return connected?WIFI_CONNECTED:WIFI_ON;}
static const char *plat_wifi_why(void){return "";}
static int plat_wifi_saved(int n,char *s){if(n || !enrolled)return 0;strcpy(s,"studio");return 1;}
static int plat_wifi_found_ap(int n,struct plat_wifi_ap *a){
    if(n>1)return 0;
    *a=(struct plat_wifi_ap){PLAT_WIFI_SEC_PSK,6,"studio"};return 1;
}
static int plat_wifi_kept(const char*s){return enrolled && !strcmp(s,"studio");}
static int plat_wifi_join(const char*s,const char*p){
    assert(!strcmp(s,"studio") && (p?!strcmp(p,"abcdefgh"):enrolled));
    enrolled=connected=1;return 0;
}
static void plat_wifi_leave(void){connected=0;}
static int plat_wifi_scans(void){return 1;}
static int plat_wifi_joined_slot(void){return connected?0:-1;}
static void plat_wifi_forget(int i){assert(i==0);enrolled=0;}
static uint32_t plat_wifi_addr(void){return connected?0xc0000201u:0;}
static int plat_wifi_scan(void){return 0;}
static int plat_wifi_step(void){return 0;}
static void plat_wifi_mode(int m){assert(m==WIFI_MODE_MAN);}
static unsigned plat_lock(void){return lock_depth++;}
static void plat_unlock(unsigned s){--lock_depth;assert(s==lock_depth);}
static int plat_net_udp_open(uint16_t p,void(*f)(void*,uint32_t,uint16_t,const uint8_t*,uint32_t,int64_t),void *c){
    assert(f && !c && !port_open);if(port_busy)return -1;port_open=p;return 0;
}
static void plat_net_udp_close(int p){assert(port_open==p);port_open=0;}
static unsigned plat_ms(void){return now_ms;}
static unsigned plat_buttons(void){return 0;}
static unsigned plat_keys(void){return 0;}
static int plat_enc(int e){(void)e;return 0;}
static void plat_restart(void){assert(0);}
#define RGB(r,g,b) 0
enum {FONT_XS,FONT_S,C_WHITE,C_BLACK};
#define cv_begin(w,h,c) ((void)0)
#define cv_blit(x,y) ((void)0)
#define text_w(f,s) ((int)strlen(s)*6)
#define cv_text(x,y,f,s,c) do {if(!strcmp(s,"abcdefgh"))++bad_text;}while(0)
#define ann_on() 1
#define ann_where() 1
#define ann_tick(t) ((void)0)
#define ann_say(label,details,flags) do { \
    assert(!strstr(label,"studio") && !strstr(label,"abcdefgh")); \
    assert(!strstr(details,"studio") && !strstr(details,"abcdefgh")); \
}while(0)
#define MDMA_WIFI_TEST
#include "../advanced/exit.h"
#include "../advanced/wifi/app.c"

int main(void)
{
    app_init();app_ui_init();app_loop();
    assert(count==1 && !listening && pending_scan);
    sweep=0;app_loop();
    assert(!pending_scan);
    controls(0,0,0,-1);
    controls(DOWN(OCTUP),DOWN(OCTUP),0,0);controls(0,0,0,0);
    assert(screen==PASSWORD);
    controls(DOWN(OCTUP),DOWN(OCTUP),1,0);controls(0,0,0,0);
    assert(length==1 && input[0]=='0' && screen==PASSWORD);
    controls(DOWN(OCTDN),DOWN(OCTDN),1,0);controls(0,0,0,0);
    assert(length==2 && input[1]=='A' && screen==PASSWORD);
    clear_input();
    controls(0,0,127,0);
    controls(DOWN(OCTUP),DOWN(OCTUP),0,0);controls(0,0,0,0);
    assert(!connected && length==7);
    type_key(7,0);dirty=1;app_frame();
    assert(!bad_text && !strcmp(input,"abcdefgh"));
    controls(DOWN(OCTUP),DOWN(OCTUP),0,0);controls(0,0,0,0);
    assert(connected && !length);
    for (unsigned i=0;i<sizeof input;i++)assert(!input[i]);
    app_loop();assert(count==1 && network[0].saved==0);
    controls(0,DOWN(PLAY),0,0);
    assert(port_open==AUDIO_PORT && listening);
    controls(0,DOWN(PLAY),0,0);
    port_busy=1;
    controls(0,DOWN(PLAY),0,0);
    assert(!listening && !port_open && !strcmp(status(),"PORT UNAVAILABLE"));
    port_busy=0;
    controls(0,DOWN(PLAY),0,0);
    assert(listening && !notice);
    write_failed=1;
    assert(!strcmp(status(),"SAVE FAILED"));dirty=1;app_frame();
    write_failed=0;
    assert(!strcmp(status(),"LISTENING"));
    uint8_t packet[512];
    for(unsigned i=0;i<512;i+=4){
        packet[i]=packet[i+2]=0;packet[i+1]=127;packet[i+3]=128;
    }
    receive_audio(0,5,0,packet,511,0);
    receive_audio(0,5,0,packet,516,0);
    assert(!write_at);
    receive_audio(0,5,0,packet,sizeof packet,0);
    receive_audio(0,6,0,packet,sizeof packet,0);
    assert(write_at==128);
    int32_t audio[512];
    app_render(audio,256,4096);
    assert(!primed && !audio[0]);
    for(unsigned i=0;i<80;i++)receive_audio(0,5,0,packet,512,0);
    assert(write_at-read_at==FRAMES);
    app_render(audio,256,4096);
    assert(primed && audio[0]==8323072 && audio[1]==-8388608);
    for(unsigned i=0;i<40;i++)app_render(audio,256,4096);
    assert(!primed && !audio[0] && !audio[511]);
    controls(0,0,0,2);controls(0,DOWN(SAVE),0,0);
    assert(screen==FORGET);
    controls(0,DOWN(OCTDN),0,0);assert(enrolled);
    controls(0,DOWN(SAVE),0,0);controls(0,DOWN(OCTUP),0,0);
    assert(!connected && !enrolled && !listening && !port_open && !lock_depth);
    screen=NAME;
    for(int i=0;i<100;i++)type_key(i%26,DOWN(OCTDN));
    assert(length==32 && input[0]=='A');
    dirty=1;app_frame();
    assert(key_char(25,0)=='z' && key_char(25,DOWN(OCTUP))==':');
    type_key(26,0);assert(length==31);
    controls(DOWN(OCTDN),DOWN(OCTDN),0,0);controls(0,0,0,0);assert(!length && screen==BROWSE);
    puts("Wi-Fi browser, masked entry, join, forget and bounded stereo playback passed");
}
