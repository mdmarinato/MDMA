// SPDX-License-Identifier: GPL-3.0-only
#include <assert.h>
#include <stdint.h>
#include <string.h>
#define MDMA_RADIO 1
#define MDMA_NETWORK 1
#define MDMA_BLE 1
static int ble;
static int mdma_ble_enabled(void){return ble;}
#include "../src/mdma_bluetooth.h"
#define BTR_RING 8192u
#define BTR_TARGET 6144u
#define RING_PUBLISH() ((void)0)
static int16_t btr_pcm[BTR_RING][2];
static uint32_t btr_r,btr_w,btr_phase,btr_rate=44100,now;
static int32_t btr_servo;
static int btr_primed,own_bta_attached,wifi,pairing,connected,fail;
static struct {int closing;} brl;
static struct {unsigned nmem;struct {uint8_t addr[6],bonded;} mem[4];} bta;
int mdma_network_active(void){return wifi;}
static uint32_t plat_ms(void){return now;}
static void plat_bt_receiver_codecs(unsigned n){assert(n==1);}
static int plat_bt_receiver_on(int on){
    own_bta_attached=1;
    if(!on)pairing=connected=0;
    return on && fail?-1:0;
}
static void plat_bt_receiver_pair(int on){pairing=on;}
static int plat_bt_receiver_pairing(void){return pairing;}
static int plat_bt_receiver_connected(void){return connected;}
static void bti_poll(void){}
static void own_bta_poll(void){}
static unsigned supply,core,locked,attempts,stuck;
static uint32_t plat_lock(void){assert(!locked);locked=1;return 512;}
static void plat_unlock(uint32_t flags){assert(flags==512 && locked);locked=0;}
static void fm1_vdc14_raise(unsigned level){
    assert(locked && level==7);
    if(++attempts>stuck)supply=level;
}
static unsigned fm1_vdc14(void){return supply;}
static void fm1_sysvdd_raise(unsigned level){
    assert(locked && supply==7 && level==15);
    if(!fail)core=level;
}
static unsigned fm1_sysvdd(void){return core;}
#include "../src/mdma_radio_power.h"
#include "../src/mdma_bluetooth_service.h"

int main(void){
    int32_t out[512]={0};
    assert(!strcmp(mdma_bt_status(),"OFF"));
    wifi=1;ble=1;
    assert(mdma_bt_enable(1)<0 && !own_bta_attached && !attempts);
    ble=0;
    stuck=3;
    assert(mdma_bt_enable(1)==-2 && !locked && attempts==3 && !core && !own_bta_attached);
    fail=1;
    assert(mdma_bt_enable(1)==-2 && !locked && attempts==6 && supply==7 && !own_bta_attached);
    fail=0;stuck=7;supply=0;
    assert(mdma_radio_power_ready() && attempts==8 && !locked && core==15);
    fail=1;
    assert(mdma_bt_enable(1)<0 && !mdma_bt_enabled());
    fail=0;
    assert(mdma_bt_enable(1)==0 && !strcmp(mdma_bt_status(),"READY"));
    now=UINT32_MAX-100;
    mdma_bt_pair(1);
    assert(!strcmp(mdma_bt_status(),"PAIRING"));
    now+=59999;
    mdma_bt_poll();
    assert(mdma_bt_pairing());
    ++now;
    mdma_bt_poll();
    assert(!mdma_bt_pairing() && !strcmp(mdma_bt_status(),"READY"));
    mdma_bt_pair(1);
    connected=1;
    mdma_bt_poll();
    char id[5];
    assert(!mdma_bt_device(0,id));
    bta.nmem=1;
    bta.mem[0].addr[0]=0x2f;
    bta.mem[0].addr[1]=0x1a;
    bta.mem[0].bonded=1;
    assert(mdma_bt_device(0,id) && !strcmp(id,"1A2F") && !mdma_bt_device(4,id));
    mdma_bt_pair(1);
    assert(!pairing && !strcmp(mdma_bt_status(),"CONNECTED"));
    btr_r=UINT32_MAX-63;
    btr_w=btr_r+BTR_TARGET-1;
    uint32_t start=btr_r;
    mdma_bt_mix(out,256);
    assert(!btr_primed && btr_r==start);
    for(unsigned i=0;i<BTR_RING;i++){
        btr_pcm[i][0]=-32768;
        btr_pcm[i][1]=32767;
    }
    ++btr_w;
    mdma_bt_mix(out,256);
    assert(btr_r==start+256 && out[0]==-16384 && out[511]==16383);
    btr_rate=48000;
    start=btr_r;
    mdma_bt_mix(out,256);
    assert(btr_r-start==278 && out[0]==-32768 && out[511]==32766);
    for(unsigned rate=44100;rate<=48000;rate+=3900){
        btr_rate=rate;
        /* A refill between callbacks keeps the last frame and fractional phase. */
        btr_r=UINT32_MAX-1;
        btr_w=0;
        btr_servo=0;
        btr_phase=2;
        btr_pcm[BTR_RING-1][0]=16384;
        btr_pcm[BTR_RING-1][1]=-16384;
        mdma_bt_mix(out,1);
        assert(btr_primed && btr_r==UINT32_MAX);
        btr_pcm[0][0]=-16384;
        btr_pcm[0][1]=16384;
        btr_w=1;
        out[0]=out[1]=0;
        mdma_bt_mix(out,1);
        /* First step leaves Q16 phase 0 or 5796. Half gain gives 8192 - phase/4. */
        const int expected=rate==44100?8192:6743;
        assert(btr_primed && out[0]==expected && out[1]==-expected);

        btr_r=UINT32_MAX;
        btr_w=0;
        btr_pcm[BTR_RING-1][0]=-30000;
        out[0]=42;out[1]=-42;
        mdma_bt_mix(out,1);
        assert(!btr_primed && !btr_phase && out[0]==42 && out[1]==-42);
        for(unsigned i=0;i<BTR_TARGET;i++){
            btr_pcm[i][0]=12000;
            btr_pcm[i][1]=-6000;
        }
        btr_w=1;
        mdma_bt_mix(out,1);
        assert(!btr_primed && out[0]==42);
        btr_w=BTR_TARGET;
        mdma_bt_mix(out,1);
        assert(btr_primed && out[0]==6042 && out[1]==-3042);
    }
    mdma_bt_enable(0);
    brl.closing=1;
    assert(!strcmp(mdma_bt_status(),"CLOSING"));
    assert(mdma_bt_busy() && mdma_bt_enable(1)<0);
    brl.closing=0;
    assert(!mdma_bt_busy() && mdma_network_active());
    wifi=0;
    assert(mdma_bt_enable(1)==0);
    wifi=1;
    mdma_bt_poll();
    assert(mdma_bt_enabled() && mdma_network_active());
    return 0;
}
