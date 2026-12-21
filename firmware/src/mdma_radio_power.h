/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
/* The pinned FM-1 BSP ramps each supply one step per 100 us. Use the
 * M-VAVE V15 levels, in regulator order, only when starting a radio.
 * Keep P33 access serialized with the watchdog. Never start RF after
 * failed readback, and never spin on a stuck register. */
int mdma_radio_power_ready(void)
{
    uint32_t flags=plat_lock();
    int ready=0;
    for(unsigned attempt=0;attempt<3 && !ready;++attempt){
        fm1_vdc14_raise(7);
        if(fm1_vdc14()!=7)continue;
        fm1_sysvdd_raise(15);
        ready=fm1_sysvdd()==15 && fm1_vdc14()==7;
    }
    plat_unlock(flags);
    return ready;
}
