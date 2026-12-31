/* SPDX-License-Identifier: GPL-3.0-only
 * Native-radio audio timing window from ALREADY EXISTING ISR counters.
 * No ISR changes, interrupt masking, reset or invented device measures.
 * First/last foreground observations bound the window, not full session;
 * maximum is the stock global high-water since boot, not per-window max. */
#pragma once
#include <stdint.h>
enum { NAW_NONE,NAW_ACTIVE,NAW_COMPLETE,NAW_INVALID };
typedef struct {
    uint32_t epoch,ms,blocks,overruns,global_max_ticks,deadline_ticks;
    unsigned state;
} NativeAudioReport;
typedef struct {
    NativeAudioReport report;
    uint32_t started,start_blocks,start_overruns;
} NativeAudioWindow;
static inline void naw_observe(NativeAudioWindow *w,uint32_t epoch,int active,uint32_t now,
        uint32_t blocks,uint32_t overruns,uint32_t global_max,uint32_t deadline)
{
    NativeAudioReport *r=&w->report;
    if(epoch!=r->epoch){
        *w=(NativeAudioWindow){{epoch,0,0,0,global_max,deadline,NAW_NONE},0,0,0};
        if(!epoch||!active)return;
        w->started=now;w->start_blocks=blocks;w->start_overruns=overruns;
        r->state=NAW_ACTIVE;
    }
    if(r->state!=NAW_ACTIVE)return;
    if(now-w->started>=86400000u){r->state=NAW_INVALID;return;}
    r->ms=now-w->started;
    r->blocks=blocks-w->start_blocks;
    r->overruns=overruns-w->start_overruns;
    r->global_max_ticks=global_max;
    if(r->overruns>r->blocks){r->state=NAW_INVALID;return;}
    if(!active)r->state=NAW_COMPLETE;
}
static inline int naw_report(const NativeAudioWindow *w,uint32_t epoch,NativeAudioReport *out)
{
    if(!epoch||!out||w->report.epoch!=epoch||w->report.state==NAW_NONE)return 0;
    *out=w->report;return 1;
}
