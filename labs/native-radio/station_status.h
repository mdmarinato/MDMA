/* SPDX-License-Identifier: GPL-3.0-only
 * Bounded foreground-only station diagnostics. No URL, peer IP, seed or
 * credentials exposed. Counters are retrospective and use the supplied
 * millisecond and 24 MHz free-running clocks: wall time, not ISR latency
 * or a qualified execution-time bound. */
#ifndef MDMA_NATIVE_STATION_STATUS_H
#define MDMA_NATIVE_STATION_STATUS_H
#include <stdint.h>
enum { NST_TICKS_PER_MS=24000,NST_PERIOD_MS=4,NST_WRAP_GUARD_MS=178000 };
enum { NSD_IDLE,NSD_ROUTE,NSD_HANDSHAKE,NSD_HTTP,NSD_BUFFER,NSD_PCM,NSD_DRAIN,NSD_DONE,NSD_FAILED };
typedef struct {
    uint32_t epoch,preset,polls,max_gap_ms,max_poll_ms,pcm_high,fifo_high,blocked;
    uint32_t start_ticks,max_poll_ticks,polls_over_period,tick_samples,tick_invalid;
    unsigned phase,error,route_error,transport_error;
    int tls_error;
} StationStatus;
typedef struct {
    StationStatus report;
    uint32_t previous;
    unsigned have_previous;
} StationStats;
static inline void nst_reset(StationStats *s,uint32_t epoch)
{
    *s=(StationStats){{0},0,0};s->report.epoch=epoch;s->report.preset=UINT32_MAX;s->report.phase=NSD_ROUTE;
}
static inline void nst_count(uint32_t *n){if(*n!=UINT32_MAX)++*n;}
static inline void nst_max(uint32_t *high,uint32_t n){if(n>*high)*high=n;}
static inline void nst_timing(StationStats *s,uint32_t begin,uint32_t end)
{
    nst_count(&s->report.polls);
    if(s->have_previous)nst_max(&s->report.max_gap_ms,begin-s->previous);
    nst_max(&s->report.max_poll_ms,end-begin);
    s->previous=begin;s->have_previous=1;
}
/* TIMER4 is independent of the millisecond ISR. Modular arithmetic
 * handles one wrap for a short service call. A duration near its full
 * 178.9s wrap is unusable; ISR ms is only a coarse ambiguity guard, not
 * a proof against every possible multi-wrap interval. */
static inline void nst_ticks(StationStats *s,int start,uint32_t ms,uint32_t begin,uint32_t end)
{
    StationStatus *d=&s->report;
    if(ms>=NST_WRAP_GUARD_MS){nst_count(&d->tick_invalid);return;}
    uint32_t elapsed=end-begin;
    if(start){d->start_ticks=elapsed;return;}
    nst_count(&d->tick_samples);nst_max(&d->max_poll_ticks,elapsed);
    if(elapsed>=NST_TICKS_PER_MS*NST_PERIOD_MS)nst_count(&d->polls_over_period);
}
#endif
