/* SPDX-License-Identifier: MPL-2.0
 * Network browser and keyboard adapted from Charles Vestal's fm1-radio
 * (494c2a6, app/app.c). Uses the fm1-base WPA2 station and DHCP client. */
#ifndef MDMA_WIFI_TEST
#include "app.h"
#include "mdma_exit.h"
#endif
#include "listen.h"

enum { BROWSE, NAME, PASSWORD, FORGET };
enum { MAX_NETWORKS=12, ROWS=6 };
static struct { char ssid[33]; int saved; } network[MAX_NETWORKS+4];
static unsigned text_octave;
static unsigned count, row, screen, length, pending_scan, previous, held;
static uint32_t sweep, drawn;
static char selected[33], input[64];
static const char *notice;
static int dirty;
#define DOWN(k) (1u << B_##k)
#define ACCENT RGB(90,233,187)
#define DIMMED RGB(170,190,206)

static const char *status(void)
{
    static const char *const names[]={"OFF","STARTING","READY","JOINING","GETTING ADDRESS","CONNECTED","FAILED"};
    if (notice) return notice;
    if (mdma_wifi_storage_error()) return "SAVE FAILED";
    if (listening) return primed?"PLAYING":"LISTENING";
    if (pending_scan) return "SCANNING";
    if (plat_wifi_state()==WIFI_FAILED || plat_wifi_state()==WIFI_ADDRESS) {
        const char *why=plat_wifi_why();
        if (why[0]) return why;
    }
    return names[plat_wifi_state()];
}

static int same_name(const char *a, const char *b)
{
    while (*a && *a==*b) { ++a; ++b; }
    return *a==*b;
}

static void refresh(void)
{
    char text[33]={0};
    count=0;
    for (int i=0; i<4 && plat_wifi_saved(i,text); ++i) {
        memcpy(network[count].ssid,text,33);
        network[count++].saved=i;
    }
    for (int i=0; i<MAX_NETWORKS; ++i) {
        struct plat_wifi_ap ap;
        if (!plat_wifi_found_ap(i,&ap)) break;
        if (ap.sec!=PLAT_WIFI_SEC_PSK || !ap.ssid_len || ap.ssid_len>32) continue;
        unsigned j=0;
        while (j<ap.ssid_len && ap.ssid[j]) { text[j]=(char)ap.ssid[j]; ++j; }
        if (j!=ap.ssid_len) continue;
        text[j]=0;
        if (plat_wifi_kept(text)) continue;
        unsigned k=0;
        while (k<count && !same_name(network[k].ssid,text)) ++k;
        if (k!=count) continue;
        memcpy(network[count].ssid,text,33);
        network[count++].saved=-1;
    }
    if (row>count+1) row=0;
    dirty=1;
}

static void clear_input(void)
{
    volatile char *p=input;
    for(unsigned i=0;i<sizeof input;++i)p[i]=0;
    length=0;
}

static void start_scan(void)
{
    listen_set(0);
    plat_wifi_leave();
    sweep=plat_wifi_scans();
    pending_scan=1;
    row=0;
    notice=0;
}

static void join(const char *pass)
{
    listen_set(0);
    notice=plat_wifi_join(selected,pass)?"CANNOT JOIN":0;
    clear_input();
    screen=BROWSE;
    pending_scan=0;
    row=0;
}

static char key_char(unsigned k,unsigned buttons)
{
    /* F3..F#5 type letters. OCT+ exposes digits and punctuation. */
    if (buttons & DOWN(OCTUP)) return "0123456789 !@#$%&*-_.,?+/:"[k];
    return (char)((buttons & DOWN(OCTDN)?'A':'a')+k);
}

static void type_key(unsigned k,unsigned buttons)
{
    if (k==26) {
        if(length)input[--length]=0;
    } else if(length<(screen==NAME?32u:63u)) {
        input[length++]=key_char(k,buttons);
        input[length]=0;
    }
}

static void controls(unsigned buttons,unsigned pressed,unsigned keys,int delta)
{
    if (screen==NAME || screen==PASSWORD) {
        /* A chord types a symbol. Only a clean tap navigates on release. */
        unsigned oct=buttons & (DOWN(OCTUP)|DOWN(OCTDN));
        if(pressed & (DOWN(OCTUP)|DOWN(OCTDN)))text_octave=oct;
        if(keys || held || oct==(DOWN(OCTUP)|DOWN(OCTDN)))text_octave=0;
        unsigned tap=oct?0:text_octave;
        if(!oct)text_octave=0;
        if((pressed & DOWN(HOME)) || tap==DOWN(OCTDN)){
            text_octave=0;clear_input();screen=BROWSE;return;
        }
        for(unsigned k=0;k<27;++k)if(keys&(1u<<k))type_key(k,buttons);
        if(tap==DOWN(OCTUP)){
            if(screen==NAME && length){
                memcpy(selected,input,33);
                clear_input();
                screen=PASSWORD;
            } else if(screen==PASSWORD && length>=8) join(input);
        }
        return;
    }
    if(screen==FORGET){
        if(pressed & DOWN(OCTUP)){
            int slot=network[row-2].saved;
            char ssid[33];
            if(slot>=0 && plat_wifi_saved(slot,ssid) && same_name(ssid,selected)){
                if(slot==plat_wifi_joined_slot()){listen_set(0);plat_wifi_leave();}
                plat_wifi_forget(slot);
                refresh();
            }
            screen=BROWSE;
        }else if(pressed & (DOWN(OCTDN)|DOWN(HOME)))screen=BROWSE;
        return;
    }
    if(delta)notice=0;
    if(delta)row=(row+count+2+(delta%(int)(count+2)))%(count+2);
    if(pressed & DOWN(PLAY)){
        if(plat_wifi_state()!=WIFI_CONNECTED)notice="JOIN FIRST";
        else {
            int enable=!listening;
            listen_set(enable);
            notice=enable && !listening?"PORT UNAVAILABLE":0;
        }
        return;
    }
    if(pending_scan)return;
    if(pressed & (DOWN(OCTUP)|DOWN(EDIT)|DOWN(SAVE))){
        notice=0;
        if(row<2){
            if(!(pressed & DOWN(OCTUP)))return;
            if(!row)start_scan();
            else {clear_input();screen=NAME;}
            return;
        }
        memcpy(selected,network[row-2].ssid,33);
        if(pressed & DOWN(SAVE)){
            if(network[row-2].saved>=0)screen=FORGET;
        }else if(network[row-2].saved>=0 && !(pressed & DOWN(EDIT)))join(0);
        else {clear_input();screen=PASSWORD;}
    }
}

void app_input_only(void)
{
    unsigned b=plat_buttons(), keys=plat_keys();
    unsigned pressed=b & ~previous, fresh=keys & ~held;
    int d=plat_enc(EN_SELECT);
    if(b!=previous || fresh || d)dirty=1;
    previous=b;
    held=keys;
    int exit_state=mode_exit(b,plat_ms());
    if(exit_state==EXIT_READY){clear_input();plat_restart();}
    if(exit_state!=EXIT_NONE){text_octave=0;return;}
    controls(b,pressed,fresh,d);
}

void app_init(void)
{
    plat_wifi_mode(WIFI_MODE_MAN);
    refresh();
    start_scan();
}
void app_ui_init(void){previous=plat_buttons();held=plat_keys();dirty=1;}
void app_loop(void)
{
    if(pending_scan==1 && !plat_wifi_scan())pending_scan=2;
    if(pending_scan && plat_wifi_state()==WIFI_FAILED && plat_wifi_step()==WIFI_STEP_FAIL){
        pending_scan=0;dirty=1;
    }
    if(screen==BROWSE && sweep!=plat_wifi_scans()){
        sweep=plat_wifi_scans();
        pending_scan=0;
        refresh();
    }
    static int old;
    int state=plat_wifi_state();
    if(state!=old){
        old=state;
        notice=0;
        if(state!=WIFI_CONNECTED && listening)listen_set(0);
        if(screen==BROWSE && state==WIFI_CONNECTED)refresh();
        dirty=1;
    }
}
void app_render(int32_t *lr,uint32_t n,uint32_t gain){listen_render(lr,n,gain);}
void app_panic(void){listen_set(0);clear_input();}
void app_say(const char *a,const char *b){(void)a;(void)b;}

static void line(unsigned i,const char *s,const char *right,int active)
{
    char text[40];
    unsigned n=0;
    while(s[n] && n<sizeof text-1){
        text[n]=(unsigned char)s[n]>=32 && (unsigned char)s[n]<127?s[n]:'?';
        ++n;
    }
    text[n]=0;
    int x=231-text_w(&FONT_XS,right);
    while(n && text_w(&FONT_S,text)>x-17)text[--n]=0;
    cv_begin(240,24,active?RGB(24,62,60):C_BLACK);
    cv_text(9,4,&FONT_S,text,active?ACCENT:C_WHITE);
    cv_text(x,5,&FONT_XS,right,DIMMED);
    cv_blit(0,24*i);
}
static char *octet(char *out,unsigned n)
{
    if(n>=100)*out++='0'+n/100;
    if(n>=10)*out++='0'+n/10%10;
    *out++='0'+n%10;
    return out;
}
void app_frame(void)
{
    app_input_only();
    /* Only public labels. Neither the selected network nor typed characters
     * belong on the USB screen reader transport. */
    if(ann_on() && (ann_where() || dirty)){
        const char *label=screen==NAME?"Network name":screen==PASSWORD?"Password":
            screen==FORGET?"Forget network":row==0?"Scan networks":row==1?"Enter network name":
            network[row-2].saved>=0?"Saved network":"Available network";
        ann_say(label,status(),ANN_NOW);
    }
    ann_tick(plat_ms());
    if(!dirty && plat_ms()-drawn<300)return;
    dirty=0;
    drawn=plat_ms();
    line(0,"MDMA / WI-FI",status(),1);
    if(screen==NAME || screen==PASSWORD){
        char chars[27], masked[64], total[3];
        for(unsigned i=0;i<26;i++)chars[i]=key_char(i,previous);
        chars[26]=0;
        memset(masked,'*',length);masked[length]=0;
        line(1,screen==NAME?"NETWORK NAME":selected,"",0);
        *octet(total,length)=0;
        const char *value=screen==NAME?input:masked;
        while(*value && text_w(&FONT_S,value)>188)++value;
        line(2,value,total,1);
        line(3,screen==NAME?"NAME 1 TO 32":"PASSWORD 8 TO 63","G5 DELETE",0);
        line(5,chars+13,"KEYS 14 TO 26",1);
        chars[13]=0;
        line(4,chars,"KEYS 1 TO 13",1);
        line(6,"HOLD OCT-","CAPITALS",0);
        line(7,"HOLD OCT+","DIGITS AND SYMBOLS",0);
        line(8,"OCT- CANCEL","OCT+ CONFIRM",0);
    }else if(screen==FORGET){
        for(unsigned i=1;i<9;i++)
            line(i,i==3?"FORGET THIS NETWORK?":i==4?selected:i==6?"OCT- CANCEL   OCT+ FORGET":"","",i==4);
    }else{
        char address[16];
        uint32_t ip=plat_wifi_addr();
        char *at=address;
        for(int i=3;i>=0;--i){at=octet(at,(ip>>(8*i))&255);*at++=i?'.':0;}
        line(1,ip?address:"2.4 GHZ / WPA2",ip?(listening?"PLAY/STOP OFF":"PLAY/STOP ON"):"OCT+ CHOOSE",0);
        unsigned first=row<ROWS?0:row-ROWS+1;
        for(unsigned j=0;j<ROWS;j++){
            unsigned k=first+j;
            if(k>count+1)line(j+2,"","",0);
            else if(k<2)line(j+2,k?"ENTER NETWORK NAME":ip?"DISCONNECT AND SCAN":"SCAN NETWORKS","",row==k);
            else line(j+2,network[k-2].ssid,network[k-2].saved>=0?(mdma_wifi_storage_error()?"IN MEMORY":"SAVED"):"",row==k);
        }
        if(mdma_wifi_storage_error())line(8,"CHANGES NOT SAVED","",0);
        else if(listening)line(8,"STEREO PCM / 44100 HZ","PORT 49152",0);
        else if(row>=2 && network[row-2].saved>=0)line(8,"EDIT PASSWORD","SAVE FORGET",0);
        else line(8,"SELECT NETWORK","OCT+ CHOOSE",0);
    }
    line(9,"HOLD HOME + GLO","RETURN TO MDMA",1);
}
