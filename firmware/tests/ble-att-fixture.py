#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Insert MDMA-specific queue checks into the pinned upstream host RF harness."""
from pathlib import Path
import sys

path = Path(sys.argv[1])
source = path.read_text()

def once(before, after):
    global source
    if source.count(before) != 1:
        raise SystemExit("Pinned BLE stack harness layout changed: " + before[:80])
    source = source.replace(before, after, 1)

once("static uint32_t out_q[512], out_t[512];",
     '''#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
#include "mdma_ble_output.h"
static int mdma_tx_probe;
static uint32_t out_q[512], out_t[512];''')
once('int ble_app_midi_peek(uint32_t *pkt, uint32_t *t)\n{',
     '''int ble_app_midi_peek(uint32_t *pkt, uint32_t *t)
{
    if (mdma_tx_probe) return le_tx_peek(pkt,t);''')
once('void ble_app_midi_pop(void) { out_r++; }',
     'void ble_app_midi_pop(void) { if (mdma_tx_probe) le_tx_pop(); else out_r++; }')
once('void ble_app_state(void) { state_calls++; }',
     '''void ble_app_state(void) {
    state_calls++;
    if (mdma_tx_probe) le_tx_state(ble_midi_ready());
}''')
once('    /* the central writes MIDI: two packets, the second continuing a SysEx */',
     '''    /* MDMA's actual bounded queue as the ATT notification producer. */
    mdma_tx_probe=1;
    le_tx_state(ble_midi_ready());
    le_tx_send(0xfa,0,0,3999);
    le_tx_send(0xf8,0,0,3999);
    c_event();
    r=c_frame(4,&n);
    {
        const uint8_t want[]={0x1b,14,0,0x80|(3999>>7),0x80|(3999&127),0xfa,
                              0x80|(3999&127),0xf8};
        check("MDMA leader Start + first Clock through actual ATT",
              r && n==sizeof want && !memcmp(r,want,sizeof want));
    }
    le_tx_volume(3,71,4000);
    c_event();
    r=c_frame(4,&n);
    {
        const uint8_t want[]={0x1b,14,0,0x80|(4000>>7),0x80|(4000&127),0xb3,7,71};
        check("MDMA local channel volume via actual ATT",
              r && n==sizeof want && !memcmp(r,want,sizeof want));
    }
    le_tx_note(0x92,65,99,4000);
    c_event();
    r=c_frame(4,&n);
    {
        const uint8_t want[]={0x1b,14,0,0x80|(4000>>7),0x80|(4000&127),0x92,65,99};
        check("MDMA subscribed queue -> actual ATT notification",
              r && n==sizeof want && !memcmp(r,want,sizeof want));
    }
    for(i=0;i<=LE_TX_QUEUE;i++)le_tx_note(0x92,66,100,4001);
    c_event();
    r=c_frame(4,&n);
    {
        const uint8_t want[]={0x1b,14,0,0x80|(4001>>7),0x80|(4001&127),0xfc,
                              0x80|(4001&127),0xb2,123,0};
        check("MDMA overflow -> Stop then CC123 actual ATT notification",
              r && n==sizeof want && !memcmp(r,want,sizeof want));
    }
    le_tx_note(0x92,67,100,4002);
    /* Unsubscribe before the queued note is eligible to be sent. */
    r=c_att((const uint8_t[]){0x12,15,0,0,0},5,&n);
    check("MDMA subscription off clears queued note",r && r[0]==0x13 && !le_tx_ready);
    le_tx_note(0x92,68,100,4003);
    c_events(2);
    check("MDMA no notification while unsubscribed",c_frame(4,&n)==0);
    r=c_att((const uint8_t[]){0x12,15,0,1,0},5,&n);
    check("MDMA resubscription has no stale notifications",
          r && r[0]==0x13 && le_tx_ready && le_tx_read==le_tx_write);
    mdma_tx_probe=0;
    le_tx_state(0);
    /* the central writes MIDI: two packets, the second continuing a SysEx */''')
path.write_text(source)
