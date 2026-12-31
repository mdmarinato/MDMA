// SPDX-License-Identifier: GPL-3.0-only
/* Real shared native audio/clock and VS snapshot/poll code with the
 * host access fixture's fake USB endpoint. The separate ATT+USB test
 * compiles the real prepared USB queue and notification functions. */
#include <stdbool.h>
#include <stdint.h>
#define MDMA_BLE_CLOCK_HOST_TEST 1
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
#include "../src/mdma_ble_clock.h"
static BleClockLeader ble_clock_state;
#define MDMA_ACCESS_EMBED 1
#include "test-access.c"

int main(int argc,char **argv)
{
    const bool observer=argc>1 && !strcmp(argv[1],"visual");
    panel_defaults();groove_publish();
    page=PAGE_STAGE;stage_enabled=true;
    mdma_audio_frame=0;fm1_ms=0;groove_enabled=0;
    ble_clock_begin(&ble_clock_state,1,1,0,120,0,0);
    groove_enabled=GROOVE_DRUMS|GROOVE_BASS|GROOVE_LEAD;
    const uint8_t hello[]={0x7d,'V','S',0,1,42};
    if(observer)assert(access_request(hello,sizeof hello));
    unsigned clocks=0;
    for(unsigned block=0;block<256;++block){
        int32_t pcm[512]={0};
        const unsigned bpm=groove_command&255u;
        fm1_ms=(uint32_t)((uint64_t)mdma_audio_frame*1000u/44100u);
        ble_clock_begin(&ble_clock_state,1,1,1,bpm,mdma_audio_frame,fm1_ms);
        mdma_audio_frame+=256;
        groove_audio(pcm,256,false);
        if(ble_clock_state.active)ble_clock_advance(&ble_clock_state,256);
        BleClockEvent event;
        while(ble_clock_pop(&ble_clock_state,&event))clocks+=event.status==0xf8;
        assert(!ble_clock_state.fault);
        blocked=(block%7)==3; /* some visual deadlines intentionally dropped */
        access_poll(true);
        assert(fwrite(pcm,sizeof pcm,1,stdout)==1);
    }
    assert(clocks && (observer?visual_packets>0:visual_packets==0));
    fprintf(stderr,"BLE ticks=%u VS snapshots=%u\n",clocks,visual_packets);
}
