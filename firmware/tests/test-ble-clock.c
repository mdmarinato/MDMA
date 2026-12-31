// SPDX-License-Identifier: GPL-3.0-only
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
#include "../src/mdma_ble_clock.h"

static void rational(unsigned bpm,unsigned block)
{
    BleClockLeader c={0};
    BleClockEvent e;
    uint32_t offset=37, total=44100u*20u, origin=offset;
    unsigned count=0;
    /* Arm on quiet frame, then begin at an actual bar offset. */
    ble_clock_begin(&c,1,1,0,bpm,0,0);
    ble_clock_begin(&c,1,1,1,bpm,0,0);
    ble_clock_bar(&c,offset,bpm);
    assert(ble_clock_pop(&c,&e) && e.status==0xfa && e.frame==offset);
    assert(ble_clock_pop(&c,&e) && e.status==0xf8 && e.frame==offset);
    ble_clock_advance(&c,block);
    for(uint32_t frame=block;frame<total;frame+=block){
        const unsigned span=total-frame<block?total-frame:block;
        ble_clock_begin(&c,1,1,1,bpm,frame,frame*1000u/44100u);
        ble_clock_advance(&c,span);
        while(ble_clock_pop(&c,&e)){
            assert(e.status==0xf8);
            ++count;
            uint32_t want=origin+(uint32_t)(((uint64_t)count*BLE_CLOCK_PERIOD+24u*bpm-1)/(24u*bpm));
            assert(e.frame==want);
        }
    }
    assert(count==(uint64_t)(total-origin)*24u*bpm/BLE_CLOCK_PERIOD);
    ble_clock_begin(&c,1,1,0,bpm,total,total*1000u/44100u);
    assert(ble_clock_pop(&c,&e) && e.status==0xfc && e.frame==total);
    assert(!ble_clock_pop(&c,&e));
    ble_clock_begin(&c,1,1,1,bpm,total,0);
    ble_clock_bar(&c,12,bpm);
    assert(ble_clock_pop(&c,&e) && e.status==0xfa);
    assert(ble_clock_pop(&c,&e) && e.status==0xf8);
}

static void safety(void)
{
    BleClockLeader c={0};BleClockEvent e;
    ble_clock_begin(&c,1,1,1,120,0,0);
    ble_clock_bar(&c,0,120);
    ble_clock_advance(&c,256);
    assert(!ble_clock_pop(&c,&e)); /* selecting mid-song does not start */
    ble_clock_begin(&c,1,1,0,120,256,10);
    ble_clock_begin(&c,1,1,1,120,512,20);
    ble_clock_bar(&c,11,120);
    assert(ble_clock_pop(&c,&e) && e.status==0xfa && e.frame==523);
    assert(ble_clock_pop(&c,&e) && e.status==0xf8);
    // Transport role off stops even if local audio keeps playing.
    ble_clock_begin(&c,0,1,1,120,768,30);
    assert(ble_clock_pop(&c,&e) && e.status==0xfc);
    ble_clock_begin(&c,1,1,1,120,1024,40);
    ble_clock_bar(&c,0,120);
    assert(!ble_clock_pop(&c,&e));
    // A real next stop/start re-arms; a full handoff faults, no resumed ticks.
    ble_clock_begin(&c,1,1,0,240,1280,50);
    ble_clock_begin(&c,1,1,1,240,1536,60);
    ble_clock_bar(&c,0,240);
    ble_clock_advance(&c,10000);
    assert(c.fault && !c.active && !ble_clock_pop(&c,&e));
    ble_clock_reset(&c);
    ble_clock_begin(&c,1,1,1,240,11536,100);
    ble_clock_bar(&c,0,240);
    assert(!ble_clock_pop(&c,&e));
    ble_clock_begin(&c,1,1,0,240,11792,110);
    ble_clock_begin(&c,1,1,1,240,12048,120);
    ble_clock_bar(&c,0,240);
    assert(ble_clock_pop(&c,&e) && e.status==0xfa);
    assert(ble_clock_pop(&c,&e) && e.status==0xf8);
    ble_clock_reset(&c); // subscriber lost.
    ble_clock_begin(&c,1,0,1,240,12304,130);
    ble_clock_bar(&c,0,240);
    ble_clock_begin(&c,1,1,1,240,12560,140);
    ble_clock_bar(&c,0,240);
    assert(!ble_clock_pop(&c,&e));
    /* Timer and frame wrap must not alter the next exact pulse. */
    ble_clock_begin(&c,1,1,0,120,UINT32_MAX-100,UINT32_MAX-10);
    ble_clock_begin(&c,1,1,1,120,UINT32_MAX-100,UINT32_MAX-10);
    ble_clock_bar(&c,40,120);
    assert(ble_clock_pop(&c,&e) && e.frame==UINT32_MAX-60);
    assert(ble_clock_pop(&c,&e) && e.frame==UINT32_MAX-60);
    ble_clock_advance(&c,1024);
    assert(ble_clock_pop(&c,&e) && e.frame==(uint32_t)(UINT32_MAX-60u+919u));
}

static void tempo_change(void)
{
    BleClockLeader c={0};BleClockEvent e;
    ble_clock_begin(&c,1,1,0,100,0,0);
    ble_clock_begin(&c,1,1,1,100,0,0);
    ble_clock_bar(&c,0,100);
    assert(ble_clock_pop(&c,&e) && e.status==0xfa);
    assert(ble_clock_pop(&c,&e) && e.status==0xf8);
    const unsigned total=10000,change=1733;
    unsigned phase=0,n=0;uint32_t expected[32];
    for(unsigned i=1;i<=total;++i){
        phase+=24u*(i<=change?100:173);
        if(phase>=BLE_CLOCK_PERIOD){phase-=BLE_CLOCK_PERIOD;expected[n++]=i;}
    }
    unsigned got=0;
    for(unsigned frame=0;frame<total;frame+=256){
        unsigned end=frame+256<total?frame+256:total;
        ble_clock_begin(&c,1,1,1,frame<change?100:173,frame,frame*1000u/44100u);
        if(frame<change && change<=end)ble_clock_bar(&c,change-frame,173);
        ble_clock_advance(&c,end-frame);
        while(ble_clock_pop(&c,&e)){
            assert(got<n && e.status==0xf8 && e.frame==expected[got++]);
        }
    }
    assert(got==n && phase==c.phase);
}

int main(void)
{
    for(unsigned bpm=60;bpm<=240;++bpm){
        rational(bpm,256);rational(bpm,127);
    }
    safety();
    tempo_change();
    assert(!ble_clock_stale(100,140) && !ble_clock_stale(10,UINT32_MAX-20));
    assert(ble_clock_stale(100,59) && ble_clock_stale(50,UINT32_MAX-1));
    assert(!ble_clock_silent(150,0) && ble_clock_silent(151,0));
    assert(!ble_clock_silent(100,UINT32_MAX-30) && ble_clock_silent(130,UINT32_MAX-30));
    puts("BLE leader: sample-exact 24 PPQN at every integer BPM, real downbeat, stop/arm/fault/reconnect and wrap passed");
}
