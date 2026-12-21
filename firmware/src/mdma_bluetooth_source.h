// SPDX-License-Identifier: GPL-3.0-only
#pragma once
/* Included after the pinned A2DP source in mdma_bluetooth_tx.c. */
#include "mdma_bluetooth_out.h"
#include "mdma_ble.h"

struct tx_buffers {
    uint32_t packets[BP_MEM_BYTES/4];
    struct mdma_bt_out sender;
    int32_t scratch[2*BT_OUT_BLOCK];
};
_Static_assert(sizeof(struct tx_buffers)<=8192*4,"A2DP exceeds receiver loan");
static struct tx_buffers *volatile tx;

static void source_stream(int on)
{
    if(tx->sender.running==on)return;
    uint32_t flags=plat_lock();
    mdma_bt_out_reset(&tx->sender,on);
    plat_unlock(flags);
    /* Never carry a partially assembled packet into the next session. */
    ba_mlen=ba_mn=ba_pcm_cnt=ba_sbc_init_done=ba_live=0;
    ba_keep_n=ba_keep_done=0;
    ba_rtp_seq=ba_rtp_ts=0;
}

int mdma_source_busy(void){return tx!=0;}

/* An established link gets the controller's 300 ms detach window. Keep
 * servicing the driver until it releases both the link and packet RAM. */
static void source_release(void)
{
    if(bti_busy() || bta.mode!=BTA_OFF)return;
    uint32_t flags=plat_lock();
    fm1_br_irqs_hold(1);
    bp_mem_set(0);
    bti.bredr_up=0; /* Reinstall the TX DMA table on the next claim. */
    own_bta_attached=0;
    tx=0;
    plat_unlock(flags);
}

int mdma_source_enable(int on)
{
    if(on){
        extern int mdma_network_active(void);
        if(tx || mdma_network_active() || mdma_ble_enabled())return -1;
        if(!mdma_radio_power_ready())return -2;
        struct tx_buffers *loan=mdma_bt_loan();
        if(!loan || plat_bta_mem(loan->packets))return -1;
        mdma_bt_out_reset(&loan->sender,0);
        tx=loan;
        own_bta_tries=0;
        ba.rejoin=0;
        plat_bta_on(1);
        plat_bta_scan(1);
        if(!bti_busy()){
            plat_bta_on(0);
            source_release();
            return -1;
        }
    }else if(tx){
        source_stream(0);
        plat_bta_on(0);
        source_release();
    }
    return 0;
}

const char *mdma_source_status(void)
{
    if(!tx)return "OFF";
    switch(bta_state()){
    case BTA_S_OFF:return "CLOSING";
    case BTA_S_SCANNING:return "SCANNING";
    case BTA_S_FOUND:return "FOUND";
    case BTA_S_NONE:return "NO DEVICES";
    case BTA_S_PAGING:return "CONNECTING";
    case BTA_S_LINKED:return "PAIRING";
    case BTA_S_SETUP:return "SETUP";
    case BTA_S_STREAMING:return bta_out_bt()?"STREAMING":"PAUSED";
    case BTA_S_REFUSED:return "REFUSED";
    case BTA_S_FAILED:return "LINK LOST";
    default:return "READY";
    }
}

int mdma_source_found(unsigned index,char name[17])
{
    if(!tx || bta.mode==BTA_OFF || index>=bta.n || bta_state()==BTA_S_SCANNING)return 0;
    if(!plat_bta_found((int)index,name))return 0;
    if(name){
        name[16]=0;
        for(unsigned i=0;name[i];i++)
            if((unsigned char)name[i]<32 || (unsigned char)name[i]>126)name[i]='?';
    }
    return 1;
}

int mdma_source_choose(unsigned index)
{
    if(!mdma_source_found(index,0) || bti_busy())return -1;
    own_bta_tries=0;
    plat_bta_pick((int)index);
    return bti_busy()?0:-1;
}

void mdma_source_capture(const int32_t *mix,uint32_t n)
{
    struct tx_buffers *active=tx;
    if(active)mdma_bt_out_capture(&active->sender,mix,n);
}

void mdma_source_poll(void)
{
    if(!tx)return;
    bti_poll();
    if(bta.mode==BTA_OFF){source_release();return;}
    own_bta_poll();
    int streaming=bta_state()==BTA_S_STREAMING && bta_out_bt() && !bp.stopping;
    source_stream(streaming);
    if(streaming){
        /* Two SBC frames per 256-frame render, both outside the audio ISR. */
        for(unsigned i=0;i<2;i++)
            if(mdma_bt_out_poll(&tx->sender,tx->scratch,bt_audio_feed)!=1)break;
    }
}
