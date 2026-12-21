// SPDX-License-Identifier: GPL-3.0-only
#pragma once
/* Foreground adapter for the Classic source role only. See docs/bluetooth-out.md
 * for the remaining receiver/controller handoff. The 0.9.5 firmware does not
 * include this file. The object probe compiles it with the pinned router. */
#include "mdma_bluetooth_out.h"

static struct mdma_bt_out sender;
static int32_t scratch[2*BT_OUT_BLOCK];

static void source_stream(int on)
{
    if(sender.running==on)return;
    uint32_t flags=plat_lock();
    mdma_bt_out_reset(&sender,on);
    plat_unlock(flags);
    /* Never carry a partially assembled packet into the next session. */
    ba_mlen=ba_mn=ba_pcm_cnt=ba_sbc_init_done=ba_live=0;
    ba_keep_n=ba_keep_done=0;
    ba_rtp_seq=ba_rtp_ts=0;
}

int mdma_source_enable(int on)
{
    if(on){
        extern int mdma_network_active(void);
        if(mdma_network_active() || bti_busy())return -1;
        if(!mdma_radio_power_ready())return -2;
        plat_bta_on(1);
        plat_bta_scan(1);
    }else{
        source_stream(0);
        plat_bta_on(0);
    }
    return 0;
}

int mdma_source_choose(unsigned index)
{
    if(bta.mode==BTA_OFF || index>=bta.n || bta_state()==BTA_S_SCANNING)return -1;
    plat_bta_pick((int)index);
    return 0;
}

void mdma_source_capture(const int32_t *mix,uint32_t n)
{
    mdma_bt_out_capture(&sender,mix,n);
}

void mdma_source_poll(void)
{
    if(!own_bta_attached)return;
    bti_poll();
    own_bta_poll();
    int streaming=bta_state()==BTA_S_STREAMING && bta_out_bt() && !bp.stopping;
    source_stream(streaming);
    if(streaming)mdma_bt_out_poll(&sender,scratch,bt_audio_feed);
}
