#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Combine actual prepared USB TX functions with the pinned simulated BLE central.

No hardware register, actual USB device or RF is used; the USB endpoint and
clock/lock calls are fakes, but event packetization, queue predicates, visual
lease/encoding and ATT code are the real source. Fail closed if layout changes.
"""
from pathlib import Path
import sys

harness, dinghy, src = map(Path, sys.argv[1:4])
usb = (dinghy / "firmware/src/usb.c").read_text()
access = (src / "mdma_access.h").read_text()


def extract(text, start, end):
    if text.count(start) != 1:
        raise SystemExit("Expected exactly one start anchor: " + start)
    a = text.index(start)
    b = text.index(end, a)
    return text[a:b].strip()


header = r'''
#include <stdbool.h>
#include <assert.h>
#define FELUCCA_OTA 1
#define MDMA_TARGET 1
#define MDMA_BLE_INTEROP_LAB 1
#define MDMA_RADIO 1
#include "mdma_ble_input.h"
#include "mdma_link.h"
#include "mdma_visual_signal.h"

static struct { uint8_t config,suspended; uint32_t tx_pkts; } usb;
#define MQ 64u
#define SXQ 64u
static uint32_t midi_out_q[MQ],sx_out_q[SXQ];
static volatile uint32_t mo_r,mo_w,so_r,so_w;
static volatile uint8_t sx_busy;
static uint8_t sx_open,usb_deck_cc;
static uint32_t usb_deck_cc_at,fm1_ms;
static uint8_t ep1tx[64],usb_sent[64];
static unsigned usb_count,usb_csr,usb_idle_calls,usb_locks;

enum { S_INDEX=1,S_TXCSR1=2 };
static uint32_t sie_rd(unsigned reg){ assert(reg==S_TXCSR1);return usb_csr; }
static void sie_wr(unsigned reg,uint32_t value){
    if(reg==S_TXCSR1)usb_csr=value;else assert(reg==S_INDEX && value==1);
}
static void fm1_usb_ep_send(unsigned ep,const void *p,unsigned n){
    assert(ep==1 && n<=64);memcpy(usb_sent,p,n);usb_count=n;
}
static uint32_t ota_now_ms(void){return fm1_ms;}
static void ota_idle(void){++usb_idle_calls;++fm1_ms;assert(!"prepared USB serial sender blocked");}
static uint32_t plat_lock(void){++usb_locks;return 0;}
static void plat_unlock(uint32_t mask){assert(mask==0 && usb_locks);--usb_locks;}

enum { CITY_COUNT=8,LAYER_COUNT=6 };
static uint32_t mdma_audio_frame,panel_drum_position=~0u,groove_command;
static unsigned groove_enabled,qa_running,qa_source,qa_external_bpm;
/* The endpoint test supplies a qualified rate. test-midi.c exercises the actual estimator. */
static unsigned qa_tempo(void){return qa_external_bpm;}
static unsigned playing_city,active_city,live_scene,panel_meter_active;
static unsigned panel_pcm_peaks[LAYER_COUNT];
static struct { unsigned solo; } sample_pattern;
static struct { unsigned bpm,scene; } groove_edits[CITY_COUNT];
static VisualSignal visual_signal;
'''
header += "\n" + extract(usb, "static void midi_out_event(uint32_t pkt)", "/* ------------------------------------------------------- descriptors")
header += "\n" + extract(usb, "static int ota_wire_send(const uint8_t *p, uint32_t n)", "static int ota_frame_get")
header += "\n" + extract(usb, "static void ep1_tx(void)", "#if FELUCCA_CDC\nstatic void ep3_rx")
header += "\n" + extract(access, "static bool access_send(const uint8_t *p,unsigned n)", '#endif\n#include "mdma_mirror.h"')
header += "\n" + extract(access, "static bool visual_send(bool connected,bool hidden)", "#endif\n\nenum { SAY_MAX")
header += "\n#undef MDMA_TARGET\n#undef FELUCCA_OTA\n"
(harness.parent / "mdma_vs_usb_fixture.h").write_text(header)

source = harness.read_text()
anchor = 'static int mdma_tx_probe;'
assert source.count(anchor) == 1
source = source.replace(anchor, '#include "mdma_vs_usb_fixture.h"\n' + anchor, 1)
anchor = "    in_pkt[in_n % 512] = pkt;"
assert source.count(anchor) == 1
source = source.replace(anchor, "    if(mdma_tx_probe)le_receive(pkt);\n" + anchor, 1)
anchor = '    for(i=0;i<=LE_TX_QUEUE;i++)le_tx_note(0x92,66,100,4001);'
assert source.count(anchor) == 1
source = source.replace(anchor, r'''
    /* Real USB queue + visual producer coexist with the already subscribed
     * simulated BLE peer. No SysEx enters the BLE notification path. */
    {
        const uint8_t hello[]={0x7d,'V','S',0,1,42};
        const uint8_t keep[]={0x7d,'V','S',4,1,42};
        usb.config=1;fm1_ms=100;
        mdma_audio_frame=44100;groove_enabled=1;playing_city=2;live_scene=1;
        groove_edits[2].bpm=120;groove_command=120;panel_drum_position=3;
        assert(visual_request(&visual_signal,hello,sizeof hello,fm1_ms));

        midi_out_event(0x643c9009);
        check("USB VS drops while an existing local musical note is queued",
              !visual_send(true,false) && so_w==so_r);
        le_tx_send(0xf8,0,0,4000);
        c_event();r=c_frame(4,&n);
        check("BLE clock notification continues with USB note pending",
              r && n==6 && r[0]==0x1b && r[5]==0xf8);
        ep1_tx();
        check("USB pending note keeps priority",usb_count==4 && usb_sent[0]==9 &&
              usb_sent[1]==0x90 && usb_sent[2]==60 && usb_sent[3]==100);
        usb_csr=0;

        fm1_ms+=50;
        check("USB VS admits one complete snapshot without blocking",
              visual_send(true,false) && so_w-so_r==7 && !usb_idle_calls && !usb_locks);
        midi_out_event(0x003c8008);
        le_tx_send(0xf8,0,0,4000);
        c_event();r=c_frame(4,&n);
        check("USB VS never appears in actual BLE clock notification",
              r && n==6 && r[5]==0xf8);
        ep1_tx();
        {
            const uint8_t want[]={0xf0,0x7d,'V','S',1,1,42,68,88,2,0,0,2,1,120,0,3,3,0,0xf7};
            uint8_t actual[20];
            unsigned pos=0;
            for(unsigned packet=0;packet<7;packet++){
                const unsigned off=packet*4;
                assert(usb_sent[off]==(packet==6?6:4));
                for(unsigned j=1;j<=3 && pos<sizeof actual;j++)actual[pos++]=usb_sent[off+j];
            }
            check("Actual USB TX emits intact VS frame then complete Note Off",
                  usb_count==32 && !memcmp(actual,want,sizeof want) &&
                  usb_sent[28]==8 && usb_sent[29]==0x80 && usb_sent[30]==60 && usb_sent[31]==0);
        }
        usb_csr=0;

        /* Host refuses further USB IN completions. One snapshot is allowed;
         * subsequent intervals must not enqueue stale snapshots. */
        fm1_ms+=50;
        assert(visual_send(true,false));
        usb_csr=1;usb_count=0;
        ep1_tx();
        check("Busy USB endpoint leaves the pending frame intact",
              !usb_count && so_w-so_r==7);
        for(unsigned k=0;k<40;k++){
            fm1_ms+=50;
            assert(visual_request(&visual_signal,keep,sizeof keep,fm1_ms));
            if(visual_send(true,false))break;
        }
        check("Stalled USB host accumulates no VS snapshot backlog",so_w-so_r==7);
        midi_out_event(0x64409009);
        le_tx_send(0xf8,0,0,4000);
        c_event();r=c_frame(4,&n);
        check("BLE clock progresses while USB endpoint is stalled",
              r && n==6 && r[5]==0xf8);
        usb_csr=0;ep1_tx();
        check("At USB recovery one snapshot and pending note fit one transfer",
              usb_count==32 && usb_sent[28]==9 && usb_sent[30]==64 &&
              so_w==so_r && mo_w==mo_r && !usb_idle_calls);
        usb_csr=0;
        usb.config=0;fm1_ms+=50;
        check("USB disconnect cancels just VS subscription",!visual_send(false,false) && !visual_signal.active && le_tx_ready);
        le_tx_send(0xf8,0,0,4000);c_event();r=c_frame(4,&n);
        check("BLE clock survives USB disconnect",r && n==6 && r[5]==0xf8);
        usb.config=1;assert(visual_request(&visual_signal,hello,sizeof hello,fm1_ms));
        check("Reconnected USB can subscribe without restarting BLE",visual_send(true,false) && le_tx_ready);
        ep1_tx();usb_csr=0;

        /* A BLE client attempting to send VS SysEx does not reach the
         * USB access service. Real ATT decoder feeds MDMA's real RX filter. */
        {
            const uint8_t request[]={0x52,14,0,0x80,0x80,0xf0,0x7d,'V','S',0,1,99,0x80,0xf7};
            c_l2cap(4,request,sizeof request);c_event();
            uint8_t st,d1,d2;
            check("BLE VS SysEx is not a MIDI event or USB subscription",
                  !mdma_ble_get(&st,&d1,&d2) && visual_signal.token==42);
            check("BLE VS SysEx is not echoed",c_frame(4,&n)==0);
        }
        fm1_ms+=50;
        check("USB VS hidden on private BT page without clock teardown",
              !visual_send(true,true) && visual_signal.active && le_tx_ready);
        le_tx_send(0xf8,0,0,4000);c_event();r=c_frame(4,&n);
        check("BLE clock remains active behind private visual page",
              r && n==6 && r[5]==0xf8);
        fm1_ms+=50;
        qa_source=3;qa_running=1;qa_external_bpm=137;groove_enabled=0;
        assert(visual_send(true,false));ep1_tx();
        /* Running follows selected BLE transport, not audible layer mask. */
        check("USB VS observes selected BLE follower tempo/transport",
              usb_count==28 && usb_sent[19]==9 && usb_sent[21]==1 && (usb_sent[22]&1));
        usb_csr=0;qa_source=qa_running=0;groove_enabled=1;
    }
''' + anchor, 1)
anchor = '    r=c_att((const uint8_t[]){0x12,15,0,1,0},5,&n);\n    check("MDMA resubscription has no stale notifications",'
assert source.count(anchor) == 1
source = source.replace(anchor, r'''
    fm1_ms+=50;
    check("USB VS subscription survives BLE unsubscribe",
          visual_send(true,false) && visual_signal.active && !le_tx_ready);
    ep1_tx();usb_csr=0;
''' + anchor, 1)
harness.write_text(source)
