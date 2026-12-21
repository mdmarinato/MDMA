/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>
#ifndef __PI32V2__
#include <string.h>
#endif

/* Main-thread observations after the platform decodes MIDI. No forwarding,
 * allocation, screen writes or timing corrections in this path. */
enum { MON_PORTS=3 };
enum { MON_CLOCK, MON_SYNC, MON_TRAFFIC, MON_NOTES, MON_HELD, MON_END };
typedef struct {
    uint32_t messages, repeats, invalid, peak, bursts, late, early, clocks;
    uint32_t max_gap, jitter, deviation, intervals, timeouts, starts, stops, transport_errors;
    uint32_t retriggers, unmatched, clearing, overflow_base;
    uint32_t last_at, last, batch_at, batch, tick_at, period_q8, snapshot_at;
    uint16_t active;
    uint8_t ticking, running, lost;
    uint8_t held[256], previous[256];
} MidiMonitor;
static MidiMonitor monitors[MON_PORTS];
/* Only keys down across two complete snapshots qualify as long holds. */
static uint8_t long_notes[MON_PORTS][256]
#ifdef MDMA_TARGET
    __attribute__((section(".pool")))
#endif
    ;
static unsigned monitor_port, monitor_view=MON_CLOCK;

static void monitor_poll(unsigned port,uint32_t now)
{
    MidiMonitor *m=monitors+port;
    if(m->running && !m->lost && now-m->tick_at>500){
        m->lost=1;
        ++m->timeouts;
        m->ticking=0;
        m->period_q8=0;
    }
    if(now-m->snapshot_at>=8000){
        for(unsigned j=0;j<256;j++){
            long_notes[port][j]=m->previous[j]&m->held[j];
            m->previous[j]=m->held[j];
        }
        m->snapshot_at=now;
    }
}

static void monitor_reset(unsigned port,uint32_t now,uint32_t overflows)
{
    MidiMonitor *m=monitors+port;
    /* Retain live transport and keys so their next releases still match. */
    memset(m,0,(uint8_t *)&m->active-(uint8_t *)m);
    m->snapshot_at=m->tick_at=now;
    m->overflow_base=overflows;
    m->ticking=m->lost=0;
    memset(m->previous,0,sizeof m->previous);
    memset(long_notes[port],0,256);
}

static void monitor_clock(MidiMonitor *m,uint32_t now)
{
    uint32_t gap=now-m->tick_at;
    m->tick_at=now;
    ++m->clocks;
    m->lost=0;
    if(!m->ticking){m->ticking=1;return;}
    if(gap>m->max_gap)m->max_gap=gap;
    if(gap>500){++m->late;m->period_q8=0;return;}
    if(!m->period_q8){
        if(!gap)++m->early;
        else m->period_q8=gap<<8;
        return;
    }
    /* Compare with a smoothed 24 PPQN interval. Outliers count but do not
     * immediately pull the reference tempo to double or half speed. */
    uint32_t expected=m->period_q8, actual=gap<<8;
    uint32_t delta=((actual>expected?actual-expected:expected-actual)+128)>>8;
    if(delta>m->jitter)m->jitter=delta;
    if(m->intervals>=1000000){m->intervals>>=1;m->deviation>>=1;}
    m->deviation+=delta;
    ++m->intervals;
    if(actual>expected+expected/2)++m->late;
    if(actual<expected/2)++m->early;
    if(actual)m->period_q8=(7*expected+actual+4)>>3;
}

static void monitor_message(unsigned source,uint8_t st,uint8_t a,uint8_t b,uint32_t now)
{
    if(!source || source>MON_PORTS)return;
    unsigned port=source-1;
    MidiMonitor *m=monitors+port;
    monitor_poll(port,now);
    ++m->messages;
    if(now-m->batch_at>=10){m->batch_at=now;m->batch=0;}
    if(++m->batch>m->peak)m->peak=m->batch;
    if(m->batch==16)++m->bursts;
    unsigned type=st&240, ch=st&15;
    if(st<128 || (st<240 && (a>127 || (type!=192 && type!=208 && b>127)))){
        ++m->invalid;
        return;
    }
    if(st==0xf8){monitor_clock(m,now);return;}
    if(st==0xfa || st==0xfb || st==0xfc){
        unsigned play=st!=0xfc;
        if(play==m->running && !m->lost)++m->transport_errors;
        if(play)++m->starts;else ++m->stops;
        m->running=play;
        m->ticking=m->lost=0;
        m->tick_at=now;
        m->period_q8=0;
        return;
    }
    if(st>=240 && st!=255)return;
    if(st!=255){
        unsigned msg=st|(a<<8)|((type==192 || type==208?0u:b)<<16);
        if(msg==m->last && now-m->last_at<=2)++m->repeats;
        m->last=msg;m->last_at=now;
    }
    if(st==255 || (type==176 && (a==120 || a==123))){
        unsigned start=st==255?0:ch*16;
        for(unsigned j=start;j<start+(st==255?256:16);j++){
            for(unsigned bits=m->held[j];bits;bits&=bits-1)--m->active;
            m->held[j]=m->previous[j]=long_notes[port][j]=0;
        }
        if(st==255){m->running=m->lost=m->ticking=0;m->period_q8=0;}
        ++m->clearing;
    }else if(type==128 || type==144){
        unsigned j=ch*16+(a>>3), bit=1u<<(a&7);
        m->previous[j]&=~bit;
        long_notes[port][j]&=~bit;
        if(type==144 && b){
            if(m->held[j]&bit)++m->retriggers;else ++m->active;
            m->held[j]|=bit;
        }else{
            if(m->held[j]&bit)--m->active;else ++m->unmatched;
            m->held[j]&=~bit;
        }
    }
}
