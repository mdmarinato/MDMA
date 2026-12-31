/* SPDX-License-Identifier: GPL-3.0-only
 * Bounded foreground-only station diagnostics. No URL, peer IP, seed or
 * credentials exposed. Counters are retrospective and use the supplied
 * millisecond clock: not ISR latency or a qualified execution-time bound. */
#ifndef MDMA_NATIVE_STATION_STATUS_H
#define MDMA_NATIVE_STATION_STATUS_H
#include <stdint.h>
enum { NSD_IDLE,NSD_ROUTE,NSD_HANDSHAKE,NSD_HTTP,NSD_BUFFER,NSD_PCM,NSD_DRAIN,NSD_DONE,NSD_FAILED };
typedef struct {
    uint32_t epoch,polls,max_gap_ms,max_poll_ms,pcm_high,fifo_high,blocked;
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
    *s=(StationStats){{0},0,0};s->report.epoch=epoch;s->report.phase=NSD_ROUTE;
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
#endif
