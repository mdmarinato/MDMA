/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include "mdma_midi_monitor.h"

int main(void)
{
    MidiMonitor *m=monitors;
    uint32_t now=UINT32_MAX-180;
    monitor_message(1,0xfa,0,0,now);
    for(unsigned i=0;i<30;i++){
        now+=20;
        monitor_message(1,0xf8,0,0,now);
        monitor_message(2,0xf8,0,0,now);
    }
    assert(m->clocks==30 && m->period_q8==5120 && !m->jitter && !m->late);
    assert(!monitors[1].running && monitors[1].clocks==30);
    monitor_message(1,0xf8,0,0,now+=40);
    monitor_message(1,0xf8,0,0,now+=1);
    assert(m->jitter>=20 && m->late==1 && m->early==1 && !m->repeats);
    monitor_poll(0,now+501);monitor_poll(0,now+600);
    assert(m->timeouts==1 && m->lost);
    monitor_message(1,0xf8,0,0,now+=700);
    assert(!m->lost && !m->period_q8);
    monitor_message(1,0xfc,0,0,now);
    monitor_message(1,0xfc,0,0,now);
    assert(!m->running && m->transport_errors==1);
    monitor_message(3,0x9f,127,1,now);
    monitor_message(1,0x9f,127,1,now);
    monitor_message(1,0x9f,127,1,now+2);
    assert(m->active==1 && m->retriggers==1 && m->repeats==1);
    monitor_poll(0,now+=8100);monitor_poll(0,now+=8100);
    assert(long_notes[0][255]==128);
    monitor_message(1,0x9f,127,0,now);
    monitor_message(1,0x8f,127,42,now);
    assert(!long_notes[0][255] && !m->active && m->unmatched==1 && monitors[2].active==1);
    for(unsigned j=0;j<2048;j++)monitor_message(1,0x90+j/128,j%128,1,now);
    assert(m->active==2048 && m->peak>=2048 && m->bursts==1);
    monitor_message(1,0xb3,123,0,now);
    assert(m->active==1920);
    monitor_reset(0,now,9);
    assert(!m->messages && !m->bursts && m->active==1920 && m->overflow_base==9);
    monitor_message(1,0x90,128,2,now);monitor_message(1,0x91,1,200,now);
    assert(m->invalid==2);
    monitor_message(1,0xff,0,0,now);
    assert(!m->active && m->clearing==1);
    puts("MIDI monitor: clocks, jitter, timeout, bursts, duplicate messages, active notes and resets passed");
}
