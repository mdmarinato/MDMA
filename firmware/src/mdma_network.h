/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "mdma_hub.h"
#include "mdma_ble.h"
#if MDMA_BT_TX
#include "mdma_bluetooth_tx.h"
#endif
/* UI state lives in the instrument. The main loop owns the station even
 * after closing the page. No passwords in the project or panel feedback. */
enum { NET_LIST, NET_NAME, NET_PASS, NET_ACTION, NET_FORGET };
enum { NET_OFF, NET_START, NET_READY, NET_JOIN, NET_ADDRESS, NET_CONNECTED, NET_FAILED };
static struct {
    unsigned screen,row,count,index,len,key;
    struct {char ssid[33];int slot;} items[16];
    char ssid[33],input[64];
    const char *notice;
    int state,scan,save,audio;
    uint32_t sweep,ip,revision;
#ifdef MDMA_NATIVE_UI_LAB
    unsigned native_phase,native_retry_pending,native_capture_ready;
    uint32_t native_epoch;
#endif
    bool active;
} net;
enum { NET_WEB_ROW=3, NET_UDP_ROW=4 };
static unsigned network_first_ssid(void){return net.state==NET_CONNECTED?5u:3u;}
static const char network_chars[]="abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 !\"#$%&'()*+,-./:;<=>?@[\\]^_`{|}~";
enum { NET_DONE=sizeof network_chars-1, NET_DEL=NET_DONE+1 };
#if MDMA_NETWORK
#ifndef MDMA_NETWORK_TEST
uint32_t plat_ms(void){return fm1_ms;}
uint32_t plat_ticks24(void){return fm1_ticks();}
uint32_t plat_lock(void)
{
    uint32_t f=fm1_icfg()&0x200u;
    (void)irq_save();
    return f;
}
void plat_unlock(uint32_t f){if(f)irq_restore(0);}
/* The UID command is a short RAM-only transaction, like fl_read_ram.
 * Adapted from Felucca's fm1_flash.h (Leo Kuroshita, Charles Vestal). */
static RAMFN int network_uid_read(uint8_t *dst)
{
    fl_saved_t s;
    if(fl_enter(&s))return -1;
    fl_cs(0);
    fl_tx(0x4B);
    for(unsigned i=0;i<4;++i)fl_tx(0);
    for(unsigned i=0;i<16;++i)dst[i]=fl_rx();
    fl_cs(1);
    fl_exit(&s);
    return 0;
}
const uint8_t *plat_chip_uid(void)
{
    static uint8_t uid[16];
    static int valid;
    if(!valid && flash_ok){
        uint32_t f=plat_lock();
        valid=FL_FAR(network_uid_read)(uid)==0;
        plat_unlock(f);
    }
    return valid?uid:0;
}
int mdma_radio_read(uint32_t at,uint8_t *dst,uint32_t n)
{
    return flash_ok?st_read(at,dst,n):-1;
}
int mdma_network_erase(uint32_t at)
{
    if(safe_boot || !flash_ok || (at!=WIFI_AT && at!=WIFI_AT+4096u))return -1;
    uint32_t took;
    fm1_wdt_feed();
    return fl_erase4k(at,&took);
}
int mdma_network_program(uint32_t at,const void *src,uint32_t n)
{
    if(safe_boot || !flash_ok || !n || n>256 || !FL_IN(at,n,WIFI_AT,WIFI_AT+8192u) ||
       (at&255u)+n>256u)return -1;
    return fl_write(at,src,n);
}
#endif
#include "mdma_preferences.h"
extern int mdma_factory_wifi(int);
extern void mdma_factory_network_stop(void);
extern int mdma_startup_load(GlobalPreferences *),mdma_startup_save(int,const GlobalPreferences *);
extern int mdma_radio_power_ready(void);
extern int mdma_network_service(int),mdma_network_audio(void),mdma_network_listen(void);
extern void mdma_network_start(void),mdma_network_disconnect(void);
extern int mdma_network_found(int,char *);
extern int plat_wifi_state(void),plat_wifi_scan(void),plat_wifi_saved(int,char *),plat_wifi_join(const char *,const char *);
extern uint32_t plat_wifi_scans(void),plat_wifi_addr(void);
extern void plat_wifi_forget(int),plat_wifi_on(int);
extern const char *plat_wifi_why(void);
int mdma_network_active(void){return net.active;}

static void network_refresh(void)
{
    net.count=0;
    for(int i=0;i<4 && plat_wifi_saved(i,net.items[net.count].ssid);++i)
        {net.items[net.count].ssid[32]=0;net.items[net.count++].slot=i;}
    for(int i=0;i<12;++i){
        char *ssid=net.items[net.count].ssid;
        int found=mdma_network_found(i,ssid);
        ssid[32]=0;
        if(found<0)break;
        if(!found)continue;
        unsigned k=0;
        for(;k<net.count;++k){
            unsigned p=0;
            while(ssid[p] && ssid[p]==net.items[k].ssid[p])++p;
            if(ssid[p]==net.items[k].ssid[p])break;
        }
        if(k==net.count)net.items[net.count++].slot=-1;
    }
    if(net.row>=net.count+network_first_ssid())net.row=0;
}
#ifdef MDMA_NATIVE_UI_LAB
#include "mdma_native_audio_diag.h"
#ifndef MDMA_NETWORK_TEST
static NativeAudioWindow native_audio_window;
static void native_audio_observe(uint32_t epoch,int active)
{
    /* Existing single-core audio ISR updates stock counters. Read a
     * coherent snapshot with at most three tries, never lock/disable IRQ. */
    for(unsigned i=0;i<3;i++){
        uint32_t before=audio_timing.blocks;
        uint32_t late=audio_timing.overruns,maximum=audio_timing.maximum;
        if(before==audio_timing.blocks){
            naw_observe(&native_audio_window,epoch,active,plat_ms(),before,late,maximum,HALF_FRAMES*544u);
            return;
        }
    }
}
int mdma_native_lab_audio_report(uint32_t epoch,NativeAudioReport *out)
{return naw_report(&native_audio_window,epoch,out);}
#endif
#endif
static void network_poll(void)
{
    if(safe_boot || (!net.active && net.state==NET_OFF && net.save<=0))return;
    int idle=quiet() && !take_active && net.screen!=NET_NAME && net.screen!=NET_PASS;
#ifdef MDMA_TARGET
    idle=idle && creative_state()==CREATIVE_LIVE;
#endif
#if MDMA_RADIO
    /* Sector erases stall code fetch. Keep servicing Wi-Fi but defer a
     * pending write while Bluetooth has link, pairing or teardown deadlines. */
    idle=idle && !mdma_ble_connected() && !mdma_bt_connected() && !mdma_bt_pairing() &&
         (!mdma_bt_busy() || mdma_bt_enabled());
#endif
#if MDMA_BT_TX
    idle=idle && !mdma_source_busy();
#endif
    int save=mdma_network_service(idle);
    int state=plat_wifi_state(),audio=mdma_network_audio();
    if((unsigned)state>NET_FAILED)state=NET_FAILED;
    uint32_t ip=state==NET_CONNECTED?plat_wifi_addr():0;
    bool refresh=false;
    if(net.scan==1 && !plat_wifi_scan()){
        net.sweep=plat_wifi_scans();
        net.scan=2;
    }
    if((net.scan==2 && plat_wifi_scans()!=net.sweep) || (net.scan && state==NET_FAILED)){
        net.scan=0;
        refresh=true;
    }
    unsigned revision=hub_revision();
#ifdef MDMA_NATIVE_UI_LAB
    unsigned native_phase=mdma_native_ui_phase();
    uint32_t native_epoch=mdma_native_lab_epoch();
#ifndef MDMA_NETWORK_TEST
    if(native_epoch)native_audio_observe(native_epoch,mdma_native_ui_running());
#endif
    unsigned retry_pending=mdma_native_ui_retry_pending();
    unsigned capture_ready=mdma_native_ui_capture_ready();
    bool native_changed=native_phase!=net.native_phase||native_epoch!=net.native_epoch||
        retry_pending!=net.native_retry_pending||capture_ready!=net.native_capture_ready;
    net.native_phase=native_phase;net.native_epoch=native_epoch;
    net.native_retry_pending=retry_pending;net.native_capture_ready=capture_ready;
#else
#define native_changed 0
#endif
    if(ip!=net.ip || state!=net.state || net.save!=save || net.audio!=audio || refresh || revision!=net.revision || native_changed){
        bool link_changed=ip!=net.ip || state!=net.state;
#ifdef MDMA_TARGET
        if(revision!=net.revision && (page==PAGE_HOME || page==PAGE_FX || page==PAGE_STAGE))panel_show();
#endif
        net.revision=revision;
        if(net.screen==NET_LIST && (state==NET_CONNECTED)!=(net.state==NET_CONNECTED))net.row=0;
        net.state=state;
        net.save=save;
        net.ip=ip;
        net.audio=audio;
        if(net.screen==NET_LIST && (refresh || (link_changed && state==NET_CONNECTED)))network_refresh();
        if(page==PAGE_ADVANCED && advanced_detail && (advanced_row==ADV_WIFI || advanced_row==ADV_RADIO))panel_show();
    }
}
#ifndef MDMA_NATIVE_UI_LAB
#undef native_changed
#endif
#endif
static void network_clear(void)
{
    volatile char *p=net.input;
    for(unsigned i=0;i<sizeof net.input;++i)p[i]=0;
    net.len=net.key=0;
}
static void network_close(void)
{
    network_clear();
    net.screen=NET_LIST;
    net.notice=0;
}
static void network_enter(void)
{
    network_close();
    net.row=0;
#if MDMA_NETWORK
    if(net.active)network_refresh();
#endif
}
static unsigned network_choices(void)
{
    if(net.screen==NET_NAME || net.screen==NET_PASS)return NET_DEL+1;
    if(net.screen==NET_ACTION)return 3;
    if(net.screen==NET_FORGET)return 1;
    return net.count+network_first_ssid();
}
static void network_turn(int delta)
{
    unsigned *v=net.screen==NET_LIST?&net.row:&net.key;
    int n=(int)network_choices();
    *v=((int)*v+delta%n+n)%n;
    net.notice=0;
}
static bool network_start(void)
{
#if MDMA_NETWORK
    if(safe_boot){net.notice="SAFE MODE";return false;}
    if(net.active)return true;
#if MDMA_BT_TX
    if(mdma_source_busy()){net.notice="STOP BT OUTPUT FIRST";return false;}
#endif
    if(!mdma_radio_power_ready()){net.notice="RADIO POWER CHECK FAILED";return false;}
    mdma_network_start();
    net.active=true;
    network_refresh();
    return true;
#else
    net.notice="RADIO OFFLINE";
    return false;
#endif
}
static void network_join(const char *password)
{
#if MDMA_NETWORK
    if(network_start()){
        if(net.state==NET_START || net.state==NET_OFF){
            net.notice="STARTING - TRY AGAIN";
            return;
        }
        mdma_network_disconnect();
        net.notice=plat_wifi_join(net.ssid,password)?"CANNOT JOIN":0;
        net.scan=0;
    }
#else
    (void)password;
    net.notice="RADIO OFFLINE";
#endif
    network_clear();
    net.screen=NET_LIST;
    net.row=0;
}
#if MDMA_NETWORK
/* The browser and direct PCM input are two different transports. Both
 * entry points share the same short-lived listener and pairing code. */
static const char *network_web_start(void)
{
    if(safe_boot || net.state!=NET_CONNECTED || !net.ip)return "CHECK WI-FI";
    if(hub_active())return 0;
    if(mdma_network_audio())return "STOP UDP AUDIO IN WI-FI FIRST";
    if(hub_open(net.ip))return "WEB PAGE UNAVAILABLE";
    radio_choice=HUB_BROWSER;
    return 0;
}
#endif
static bool network_radio_requested(uint32_t b)
{
    return b==(1u<<BTN_OCT_UP) && net.screen==NET_LIST &&
        net.state==NET_CONNECTED && net.row==NET_WEB_ROW;
}

static bool network_buttons(uint32_t b)
{
    if(b&(1u<<BTN_OCT_DOWN)){
        if(net.screen==NET_LIST)return false;
        unsigned next=net.screen==NET_FORGET?NET_ACTION:NET_LIST;
        network_close();
        net.screen=next;
#if MDMA_NETWORK
        if(next==NET_LIST && net.active)network_refresh();
#endif
        return true;
    }
    if(b!=(1u<<BTN_OCT_UP))return true;
#if MDMA_NETWORK
    if(safe_boot){net.notice="SAFE MODE";return true;}
#endif
    net.notice=0;
    if(net.screen==NET_NAME || net.screen==NET_PASS){
        bool name=net.screen==NET_NAME;
        unsigned max=name?32u:63u;
        if(net.len>max || net.key>NET_DEL){network_clear();net.notice="INPUT RESET";return true;}
        if(net.key==NET_DEL){
            if(net.len)net.input[--net.len]=0;
        }else if(net.key==NET_DONE){
            if(net.len<(name?1u:8u)){net.notice=name?"ENTER NAME":"MINIMUM 8";return true;}
            if(name){
#if MDMA_NETWORK
                if(!network_start())return true;
#endif
                memcpy(net.ssid,net.input,33);
                network_clear();
                net.screen=NET_PASS;
            }else network_join(net.input);
        }else if(net.len<max){
            net.input[net.len++]=network_chars[net.key];
            net.input[net.len]=0;
        }else net.notice="FULL";
        return true;
    }
    if(net.screen==NET_ACTION){
        if(net.key==0)network_join(0);
        else if(net.key==1){network_clear();net.screen=NET_PASS;}
        else {net.screen=NET_FORGET;net.key=0;}
    }else if(net.screen==NET_FORGET){
#if MDMA_NETWORK
        mdma_network_disconnect();
        /* Joining can reorder saved networks while a dialog is open.
         * Recheck the identity before deleting a slot. */
        char ssid[33];
        for(int i=0;i<4 && plat_wifi_saved(i,ssid);++i){
            unsigned j=0;
            while(net.ssid[j] && net.ssid[j]==ssid[j])++j;
            if(net.ssid[j]==ssid[j]){plat_wifi_forget(i);break;}
        }
        network_refresh();
#endif
        network_close();
        net.row=0;
    }else if(net.row==2){
#if MDMA_NETWORK
        if(net.active){
            mdma_network_disconnect();
            plat_wifi_on(0);
            net.active=false;
            net.scan=net.count=net.row=0;
        }else network_start();
#else
        network_start();
#endif
    }else if(net.scan)return true;
    else if(net.row==0){
        if(network_start()){
#if MDMA_NETWORK
            mdma_network_disconnect();
            net.scan=1;
#endif
        }
    }else if(net.row==1){network_clear();net.screen=NET_NAME;}
    else if(net.state==NET_CONNECTED && net.row==NET_WEB_ROW){
        /* The panel handles this route and owns the Radio detail screen. */
    }else if(net.state==NET_CONNECTED && net.row==NET_UDP_ROW){
#if MDMA_NETWORK
        if(hub_active())net.notice="CLOSE RADIO WITH ENV FIRST";
        else if(mdma_network_listen())net.notice="PORT UNAVAILABLE";
#endif
    }else{
        net.index=net.row-network_first_ssid();
        if(net.index<net.count){
            memcpy(net.ssid,net.items[net.index].ssid,33);
            network_clear();
            net.screen=net.items[net.index].slot<0?NET_PASS:NET_ACTION;
        }
    }
    return true;
}
