// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "fm1_ble.h"
#include "fm1_wifi.h"
#include "fm1_wifi_wlc.h"

// RX DMA can only reach low SRAM. Keep this in ordinary BSS, outside the pool.
static uint32_t radio_rx[(FM1_WIFI_RX_MAX+8)/4+1];
static uint32_t radio_paths, radio_ready_paths, radio_filter;
static bool radio_initialized;

static bool radio_start(void)
{
    radio_paths=fm1_wifi_rd(FM1_WL_EN);
    if(!radio_initialized){
        static const uint8_t crystal[]={11,11}, trim[]={1,7,4,7,11,1,7}, blank[68]={0};
        fm1_rf_cal_on=1;
        fm1_ble_rf_init(crystal,trim,blank,blank);
        radio_ready_paths=fm1_wifi_rd(FM1_WL_EN);
        radio_initialized=true;
    }
    if(fm1_ble_rf_stat.bad_op || fm1_ble_rf_stat.spi_timeouts || fm1_ble_rf_stat.bbp_timeouts ||
       !fm1_rfc_trimmed || fm1_rfc_trim_rc || fm1_rfc_scan_rc){
        fm1_wifi_wr(FM1_WL_EN,radio_paths);
        return false;
    }
    fm1_wifi_wr(FM1_WL_EN,radio_ready_paths);
    radio_filter=fm1_wifi_mac_rd(FM1_WIFI_RX_FILTER);
    fm1_wifi_up(fm1_wlc_hi,fm1_wlc_c,FM1_WLC_N);
    fm1_wifi_mac_wr(FM1_WIFI_RX_FILTER,FM1_WIFI_RX_FILTER_ALL);
    fm1_wifi_set_channel(1);
    return true;
}

static void radio_stop(void)
{
    fm1_wifi_mac_wr(FM1_WIFI_RX_FILTER,radio_filter);
    fm1_wifi_wr(FM1_WL_EN,radio_paths);
}
