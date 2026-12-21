/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>
enum { BAT_UNKNOWN, BAT_CELL, BAT_USB, BAT_CHARGING, BAT_FULL };
static unsigned battery_supply;
static int battery_percent=-1;

/* Estimates between the ADC thresholds used by the pinned FM-1 Audio
 * Router (531 / 561 / 591 at 25 / 50 / 75%). Not a fuel-gauge reading. */
static int battery_estimate(int raw)
{
    if(raw<=0 || raw>=1023)return -1;
    if(raw<=501)return 0;
    if(raw>=621)return 100;
    return ((raw-501)*100+60)/120;
}

/* AC79 P33: LDO5V_DET, CHARGE_EN, CHARGE_FULL_FLAG. A detected
 * supply without an active internal charger is not proof of charging. */
static unsigned battery_decode(unsigned ldo,unsigned con,unsigned rd,int host)
{
    if(ldo==255u && con==255u && rd==255u)return host?BAT_USB:BAT_UNKNOWN;
    if(!(ldo&0x20u))return host?BAT_USB:BAT_CELL;
    if(!(con&1u))return BAT_USB;
    return rd&1u?BAT_FULL:BAT_CHARGING;
}

static int battery_poll(unsigned now)
{
#ifdef MDMA_TARGET
    static unsigned at;
    static int level_q4;
    static int first=1;
    if(!first && now-at<500u)return 0;
    first=0;
    at=now;
    int raw=fm1_adc_read(FM1_ADC_BATT);
    if(raw>0 && raw<1023)
        level_q4=level_q4?level_q4+(16*raw-level_q4)/4:16*raw;
    unsigned saved=plat_lock();
    unsigned old_timeout=fm1_p33_timeouts;
    unsigned ldo=fm1_p33_read(0xa1u),con=fm1_p33_read(0x1au),rd=fm1_p33_read(0x19u);
    /* Some boards never assert the internal detector. A live USB data
     * connection is additional evidence of power, not of charging.
     * Dinghy uses the frame counter to mark unplug/suspend even if the
     * stale USB configuration is still set. */
    int host=usb.config && !usb.suspended;
    unsigned status=old_timeout==fm1_p33_timeouts?battery_decode(ldo,con,rd,host):
        host?BAT_USB:BAT_UNKNOWN;
    plat_unlock(saved);
    int pct=battery_estimate(raw<=0 || raw>=1023?raw:level_q4/16);
    if(pct==battery_percent && status==battery_supply)return 0;
    battery_percent=pct;battery_supply=status;
    return 1;
#else
    (void)now;
    return 0;
#endif
}
