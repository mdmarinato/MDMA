/* SPDX-License-Identifier: GPL-3.0-only
 * Native, foreground-only station. The FM-1 radio startup and calibration
 * belong to the same Bluetooth driver, even when Bluetooth music is off. */
#if MDMA_NETWORK
#include <stdint.h>
#define FM1B_WIFI 1
#define FM1B_WIFI_OWN 1
#define FM1B_BLE 1
#define FM1B_BLE_OWN 1
#include "plat.h"
#include "fm1_time.h"
#ifdef __PI32V2__
#ifdef MDMA_NATIVE_STATION_LAB
#include <stddef.h>
void *memcpy(void *,const void *,size_t);
void *memset(void *,int,size_t);
int memcmp(const void *,const void *,size_t);
#else
void *memcpy(void *,const void *,unsigned);
void *memset(void *,int,unsigned);
int memcmp(const void *,const void *,unsigned);
#endif
#else
#include <string.h>
#endif
void mdma_radio_random(uint8_t *,uint8_t);
uint32_t mdma_wifi_iq(const uint8_t *);
void mdma_wifi_bbp(uint32_t,uint32_t,uint32_t);
int mdma_radio_read(uint32_t,uint8_t *,uint32_t);
int mdma_network_erase(uint32_t);
int mdma_network_program(uint32_t,const void *,uint32_t);

/* Retain the RC1 A/B object number, sectors and header format. Constrain
 * every erase and program at the flash boundary in mdma_network.h too. */
enum { OBJ_WIFI=3, OBJ_NOBJ=4 };
#define APP_STORE_MAP {0,0,0,0xD2000u}
#define APP_STORE_BOUNCE 1
/* One CRC-covered header word, outside the network and city payloads.
 * All ordinary station writes preserve the last committed preference. */
static uint32_t startup_word=0xffffffffu;
#define MDMA_STARTUP_WORD startup_word
#include "mdma_preferences.h"
static GlobalPreferences committed_prefs;
#define MDMA_GLOBAL_PREFS committed_prefs
#include "../device/storage.c"
static int st_read(uint32_t at,void *dst,uint32_t n){return mdma_radio_read(at,dst,n);}
static int st_erase(uint32_t at){return mdma_network_erase(at);}
static int st_prog(uint32_t at,const void *p,uint32_t n){return mdma_network_program(at,p,n);}
#include "wifi_nets.h"
static struct wn_store pending_record, saved_record;
static int save_pending,save_error;
#ifdef MDMA_NATIVE_STATION_LAB
static void mdma_native_stop_current(void);
#endif
void mdma_factory_network_stop(void)
{
#ifdef MDMA_NATIVE_STATION_LAB
    mdma_native_stop_current();
#endif
    save_pending=save_error=0;
    memset(&pending_record,0,sizeof pending_record);
}

/* Factory reset owns only the two native MDMA Wi-Fi/preferences slots.
 * An unrecognized sector blocks the reset before any erase is attempted. */
static int wifi_factory_blank(uint32_t at)
{
    uint8_t bytes[64];
    for(unsigned j=0;j<4096u;j+=sizeof bytes){
        if(st_read(at+j,bytes,sizeof bytes))return 0;
        for(unsigned k=0;k<sizeof bytes;k++)if(bytes[k]!=255)return 0;
    }
    return 1;
}
int mdma_factory_wifi(int erase)
{
    if(save_pending)return -1;
    unsigned owned=0;
    for(unsigned i=0;i<2;i++){
        st_hdr_t h;
        uint32_t at=st_sector(OBJ_WIFI,i);
        if(!st_head(OBJ_WIFI,i,&h) && h.len==sizeof saved_record && !st_body(OBJ_WIFI,i,&h)){
            owned|=1u<<i;
            continue;
        }
        if(!wifi_factory_blank(at))return -1;
    }
    if(erase)
        for(unsigned i=0;i<2;i++)if(owned>>i&1u){
            const uint32_t at=st_sector(OBJ_WIFI,i);
            if(st_erase(at) || !wifi_factory_blank(at))return -1;
        }
    return 0;
}
#define DISPLAY_TAG 0x44535000u
int mdma_startup_load(GlobalPreferences *prefs)
{
    st_hdr_t h;
    mdma_store_read_failed=0;
    int slot=st_current(OBJ_WIFI,&h);
    if(mdma_store_read_failed)return -1;
    startup_word=slot>=0?h.rsv[0]:0xffffffffu;
    if(mdma_pref_header(startup_word)){
        if(st_read(st_sector(OBJ_WIFI,slot)+MDMA_PREF_OFFSET,&committed_prefs,sizeof committed_prefs) ||
           st_crc32(&committed_prefs,sizeof committed_prefs)!=h.rsv[1]){
            save_error=1;
            return -1;
        }
        *prefs=committed_prefs;
        return (int)(startup_word&((startup_word&~511u)==MDMA_PREF_TAG?511u:MDMA_DISPLAY_VALUE_MASK));
    }
    return (startup_word&~511u)==DISPLAY_TAG?(int)(startup_word&511u):MDMA_DISPLAY_UNSET;
}

/* Run only when idle. Reuse the existing A/B transaction, copy the
 * exact current payload and commit the updated header last. */
int mdma_startup_save(int value,const GlobalPreferences *prefs)
{
    if(save_pending || save_error || (unsigned)value>MDMA_DISPLAY_VALUE_MASK)return -1;
    st_hdr_t h;
    struct wn_store raw;
    mdma_store_read_failed=0;
    int slot=st_current(OBJ_WIFI,&h);
    if(mdma_store_read_failed)return -1;
    if(slot<0)wn_reset(&raw);
    else if(h.len!=sizeof raw || st_load(OBJ_WIFI,&raw,sizeof raw)!=(int)sizeof raw ||
            mdma_store_read_failed)return -1;
    uint32_t old=startup_word;
    GlobalPreferences previous=committed_prefs;
    committed_prefs=*prefs;
    startup_word=(value<=511?MDMA_PREF_TAG:MDMA_PREF_V2_TAG)|(unsigned)value;
    int rc=st_save(OBJ_WIFI,&raw,sizeof raw);
    memset(&raw,0,sizeof raw);
    if(rc){startup_word=old;committed_prefs=previous;}
    return rc;
}
static int net_load(uint32_t obj,void *dst,uint32_t n)
{
    if(obj!=OBJ_WIFI || n!=sizeof saved_record)return -1;
    int size=st_load(obj,dst,n);
    if(size!=(int)n || !wn_load(&saved_record,dst))wn_reset(&saved_record);
    saved_record.mode=WN_MODE_MAN;
    return size;
}
static int net_stage(uint32_t obj,const void *src,uint32_t n)
{
    if(obj!=OBJ_WIFI || n!=sizeof pending_record)return -1;
    /* Power is session-local. A scan or toggling the shared radio
     * must never erase a sector or compete with the synth's autosave. */
    memcpy(&pending_record,src,n);
    pending_record.mode=WN_MODE_MAN;
    save_pending=memcmp(&pending_record,&saved_record,n)!=0;
    if(!save_pending)save_error=0;
    return 0;
}
#define plat_store_load net_load
#define plat_store_save net_stage
#define ble_hw_rand mdma_radio_random
#define fm1_rf_cal_wifi_iq mdma_wifi_iq
#define fm1_bbp_win_wr mdma_wifi_bbp
#define flash_ok 1
#include "mdma_hub.h"
static int mdma_hub_frame(const uint8_t *,uint32_t,uint32_t);
#ifdef MDMA_NATIVE_STATION_LAB
static int mdma_native_frame(const uint8_t *,uint32_t);
static void mdma_native_rx_metadata(uint8_t);
#ifdef MDMA_NATIVE_RX_BENCH
static void mdma_native_rx_observe(const uint8_t *,uint32_t,uint32_t);
#endif
static void mdma_native_association_changed(void);
#endif
#include "wifi_own.c"

/* Hand off only unfragmented TCP to our station on the local network.
 * Keep the existing ARP, DHCP, UDP and EAPOL handlers unchanged. */
static int mdma_hub_frame(const uint8_t *f,uint32_t len,uint32_t hl)
{
#ifdef MDMA_NATIVE_STATION_LAB
    if(mdma_native_frame(f,len))return 1;
#endif
    static const uint8_t ipv4[]={0xaa,0xaa,3,0,0,0,8,0};
    if(!hub_active() || len<hl+48 || memcmp(f+hl,ipv4,8) ||
       memcmp(f+4,wl.sta.mac,6) || memcmp(f+10,wl.sta.bssid,6))return 0;
    const uint8_t *ip=f+hl+8;
    if(ip[9]!=6)return 0;
    uint32_t src=wip_read_u32_be(ip+12),mask=wl.ip.netmask;
    if(!mask || !src || src==wl.ip.ip || ((src^wl.ip.ip)&mask) ||
       wip_read_u32_be(ip+16)!=wl.ip.ip || ip[0]!=0x45 ||
       (wip_read_u16_be(ip+6)&0x3fff) || wip_read_u16_be(ip+22)!=80)return 1;
    wifi_ip_arp_learn(&wl.ip,src,f+16);
    hub_input(ip,len-hl-8);
    return 1;
}
int hub_output(uint32_t ip,const uint8_t *data,uint32_t length)
{
    uint8_t mac[6],*tx=own_frame();
    if(!wl.on || !wl.ip.ip || length>544 || !arp_lookup(&wl.ip,ip,mac))return -1;
    uint32_t offset=build_80211_data_hdr(&wl.ip,mac,0x0800u,tx);
    if(offset+length+6u>sizeof wifi_txb-FM1_WIFI_TX_HDR)return -1;
    memcpy(tx+offset,data,length);
    /* The WDMA length includes six bytes beyond the MAC frame. */
    memset(tx+offset+length,0,6);
    wl_send(offset+length);
    return 0;
}
#define MDMA_CLIP_INSERT
int mdma_clip_post_begin(int playing);
void mdma_clip_post_frame(int *,int *);
#include "mdma_network_listen.h"
#ifdef MDMA_NATIVE_STATION_LAB
#include "mdma_native_station_driver.h"
#endif

void mdma_network_idle(void)
{
    static uint32_t last;
    if(!wl.on || !wl.ip.ip || (!listening && !hub_active()))return;
    uint32_t now=plat_ms();
    if(now-last<4u)return;
    last=now;
    wl_poll();
#ifdef MDMA_NATIVE_STATION_LAB
    if(mdma_native_running()){mdma_native_service();return;}
#endif
    hub_drain();
}

int mdma_network_service(int quiet)
{
    if(listening==1)listen_expire(plat_ms());
    wifi_poll();
#ifdef MDMA_NATIVE_STATION_LAB
    mdma_native_service();
#endif
    hub_poll(plat_wifi_state()==WIFI_CONNECTED?plat_wifi_addr():0);
    if(listening && plat_wifi_state()!=WIFI_CONNECTED)listen_set(0);
    if(save_pending && quiet && !listening && !hub_active()){
        save_error=st_save(OBJ_WIFI,&pending_record,sizeof pending_record)!=0;
        if(!save_error)saved_record=pending_record;
        memset(&pending_record,0,sizeof pending_record);
        save_pending=0;
    }
    return save_pending?1:save_error?-1:0;
}
void mdma_network_start(void){plat_wifi_mode(WIFI_MODE_MAN);}
void mdma_network_disconnect(void)
{
#ifdef MDMA_NATIVE_STATION_LAB
    mdma_native_stop_current();
#endif
    hub_close();
    listen_set(0);
    /* Leaving in WIFI_STARTING would skip the shared radio initialization. */
    if(plat_wifi_state()!=WIFI_STARTING)plat_wifi_leave();
}
int mdma_network_audio(void){
    if(!listening)return 0;
    if((listening==1 && !source_ip) || plat_ms()-last_packet>=250u)return 1;
    return primed?2:3;
}
int mdma_network_listen(void)
{
#ifdef MDMA_NATIVE_STATION_LAB
    if(mdma_native_running()){mdma_native_stop_current();return 0;}
#endif
    if(hub_active())return -1;
    if(listening){listen_set(0);return 0;}
    if(plat_wifi_state()!=WIFI_CONNECTED)return -1;
    listen_set(1);
    return listening?0:-1;
}
int mdma_network_found(int i,char *s)
{
    struct plat_wifi_ap ap;
    if(!plat_wifi_found_ap(i,&ap))return -1;
    if(ap.sec!=PLAT_WIFI_SEC_PSK || !ap.ssid_len || ap.ssid_len>32)return 0;
    for(unsigned j=0;j<ap.ssid_len;++j){
        if(!ap.ssid[j])return 0;
        s[j]=(char)ap.ssid[j];
    }
    s[ap.ssid_len]=0;
    return !plat_wifi_kept(s);
}
#endif
