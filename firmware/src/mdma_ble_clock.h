// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>
/* Audio producer, foreground consumer. The phase is in 24*bpm units per
 * rendered 44.1 kHz frame. No BLE calls, polling or allocation in the ISR.
 * Events carry their actual sample offset; the foreground timestamps BLE. */
enum { BLE_CLOCK_QUEUE=16, BLE_CLOCK_PERIOD=44100u*60u };
typedef struct {
    uint32_t frame,ms;
    uint8_t status;
} BleClockEvent;
typedef struct {
    BleClockEvent events[BLE_CLOCK_QUEUE];
    volatile uint32_t write,read;
    uint32_t phase,position,base_frame,base_ms;
    unsigned bpm;
    uint8_t active,armed,eligible;
    volatile uint8_t fault;
} BleClockLeader;

static void ble_clock_fail(BleClockLeader *c)
{
    c->active=c->armed=0;
    c->fault=1;
}

static int ble_clock_emit(BleClockLeader *c,uint8_t st)
{
    uint32_t w=c->write;
    if(w-c->read==BLE_CLOCK_QUEUE){ble_clock_fail(c);return 0;}
    c->events[w&(BLE_CLOCK_QUEUE-1)]=(BleClockEvent){
        c->base_frame+c->position,c->base_ms+c->position*1000u/44100u,st};
    RING_PUBLISH();
    c->write=w+1;
    return 1;
}

/* Runs at every audio block, including idle blocks. Entering lead during
 * playback, reconnecting, or recovering a fault never starts mid-song. */
static void ble_clock_begin(BleClockLeader *c,int selected,int peer,int playing,
                            unsigned bpm,uint32_t frame,uint32_t ms)
{
    c->base_frame=frame;c->base_ms=ms;c->position=0;
    c->bpm=bpm?bpm:132;
    c->eligible=selected && peer && playing;
    if(!selected || !peer || !playing){
        if(c->active && peer && !c->fault)ble_clock_emit(c,0xfc);
        c->active=0;c->phase=0;
        c->armed=selected && peer && !playing && !c->fault;
    }
}

/* Advance an exact span through the render clock, with at most one division
 * for each delivered tick plus the block boundary. Swing does not distort MIDI
 * clock; changing BPM retains the fractional phase. */
static void ble_clock_advance(BleClockLeader *c,uint32_t end)
{
    if(end<c->position)return;
    while(c->active && c->position<end){
        const uint32_t rate=24u*c->bpm;
        const uint32_t due=(BLE_CLOCK_PERIOD-c->phase+rate-1)/rate;
        const unsigned left=end-c->position;
        if(due>left){c->phase+=left*rate;break;}
        c->phase+=due*rate-BLE_CLOCK_PERIOD;
        c->position+=due;
        if(!ble_clock_emit(c,0xf8))break;
    }
    c->position=end;
}

/* Called at actual sequencer bar start, after a queued city is selected. */
static void ble_clock_bar(BleClockLeader *c,uint32_t offset,unsigned bpm)
{
    ble_clock_advance(c,offset);
    c->bpm=bpm?bpm:132;
    if(!c->active && c->armed && c->eligible && !c->fault){
        c->armed=0;c->phase=0;c->active=1;
        if(ble_clock_emit(c,0xfa))ble_clock_emit(c,0xf8);
    }
}

/* Foreground holds the platform interrupt lock for this explicit boundary. */
static void ble_clock_reset(BleClockLeader *c)
{
    c->read=c->write;
    c->active=c->armed=c->eligible=c->fault=0;
    c->phase=0;
}

static int ble_clock_pop(BleClockLeader *c,BleClockEvent *event)
{
    uint32_t r=c->read;
    if(r==c->write || c->fault)return 0;
    RING_PUBLISH();
    *event=c->events[r&(BLE_CLOCK_QUEUE-1)];
    RING_PUBLISH();
    c->read=r+1;
    return 1;
}

/* A future render-offset timestamp is legal, including across wrap. Late
 * events must not be delivered as a burst to catch up the receiver. */
static int ble_clock_stale(uint32_t now,uint32_t event_ms)
{return (int32_t)(now-event_ms)>40;}
static int ble_clock_silent(uint32_t now,uint32_t last)
{return now-last>150u;}
