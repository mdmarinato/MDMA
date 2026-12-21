// SPDX-License-Identifier: GPL-3.0-only
/* Exercise the real role adapter with a model of the asynchronous radio.
 * No simulated packets count as a successful pairing on hardware. */
#include <assert.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#define MDMA_RADIO 1
#define MDMA_BT_TX 1
#define BP_MEM_BYTES 17728
#include "../src/mdma_bluetooth_tx.h"
enum { BTA_OFF, BTA_S_OFF=0, BTA_S_SCANNING, BTA_S_FOUND, BTA_S_NONE, BTA_S_PAGING,
       BTA_S_LINKED, BTA_S_SETUP, BTA_S_STREAMING, BTA_S_REFUSED, BTA_S_FAILED };
static struct { unsigned mode,n; } bta;
static struct { int bredr_up; } bti;
static struct { int stopping; } bp;
static struct { int rejoin; } ba;
static int ba_mlen,ba_mn,ba_pcm_cnt,ba_sbc_init_done,ba_live,ba_keep_n,ba_keep_done,ba_rtp_seq,ba_rtp_ts;
static int own_bta_attached,own_bta_tries,busy,state,frames,wifi,ble,rx,holds,closing,power=1;
static void *memory;
static uint32_t plat_lock(void){return 0;}
static void plat_unlock(uint32_t flags){(void)flags;}
static void fm1_br_irqs_hold(int on){holds=on;}
static int bti_busy(void){return busy;}
static int bta_state(void){return state;}
static int bta_out_bt(void){return 1;}
static int mdma_radio_power_ready(void){return power;}
int mdma_network_active(void){return wifi;}
int mdma_ble_enabled(void){return ble;}
static void *mdma_bt_loan(void);
static int plat_bta_mem(void *ptr){assert(!memory);memory=ptr;return 0;}
static void bp_mem_set(void *ptr){assert(!busy && holds && !ptr);memory=ptr;}
static void plat_bta_on(int on)
{
    assert(memory);
    bta.mode=on;
    if(on)own_bta_attached=1;
    else{
        if(state==BTA_S_STREAMING)closing=2;
        else busy=0;
        state=BTA_S_OFF;
    }
}
static void plat_bta_scan(int on)
{
    assert(on && own_bta_attached && !bti.bredr_up);
    state=BTA_S_SCANNING;busy=bti.bredr_up=1;holds=0;
}
static void plat_bta_pick(int i){assert(!busy && i==0);state=BTA_S_PAGING;busy=1;}
static int plat_bta_found(int i,char *name)
{
    if(i!=0)return 0;
    if(name)strcpy(name,"Test\nHeadset");
    return 1;
}
static void bti_poll(void){if(closing && !--closing)busy=0;}
static void own_bta_poll(void){}
static int bt_audio_feed(const int32_t *p,uint32_t n)
{
    assert(memory && n==128 && p[0]==17);
    frames++;
    return 1;
}
#include "../src/mdma_bluetooth_source.h"
static struct tx_buffers ring;
static void *mdma_bt_loan(void){return rx?0:&ring;}
int main(void)
{
    int32_t pcm[512]={0};
    pcm[0]=pcm[256]=17;
    char name[17];
    wifi=1;assert(mdma_source_enable(1)<0);wifi=0;
    ble=1;assert(mdma_source_enable(1)<0);ble=0;
    rx=1;assert(mdma_source_enable(1)<0);rx=0;
    power=0;assert(mdma_source_enable(1)==-2);power=1;
    for(int i=0;i<4;i++){
        assert(!mdma_source_enable(1));
        assert(!mdma_source_found(0,name) && mdma_source_choose(0)<0);
        state=BTA_S_FOUND;bta.n=1;busy=0;
        assert(mdma_source_found(0,name) && !strcmp(name,"Test?Headset"));
        assert(mdma_source_choose(1)<0 && !mdma_source_choose(0));
        state=BTA_S_STREAMING;
        mdma_source_poll();
        mdma_source_capture(pcm,256);
        mdma_source_poll();
        assert(frames==(i+1)*2);
        ba_mlen=72;
        assert(!mdma_source_enable(0) && mdma_source_busy() && !ba_mlen);
        mdma_source_poll();
        assert(memory && mdma_source_enable(1)<0);
        mdma_source_poll();
        assert(!memory && !mdma_source_busy() && holds && !bti.bredr_up);
        memset(&ring,0x42,sizeof ring);
        mdma_source_capture(pcm,256);
        assert(ring.sender.write==0x42424242);
    }
    assert(!mdma_source_enable(1));
    assert(!mdma_source_enable(0) && !mdma_source_busy());
    puts("BT OUT role: exclusive loans, scan, feed, detach, reattach and cancellation passed");
}
