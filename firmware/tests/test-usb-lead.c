// SPDX-License-Identifier: GPL-3.0-only
#include <assert.h>
#define DINGHY_HOST 1
#define MDMA_BLE_CLOCK_HOST_TEST 1
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
#define APP_VER "test"
#define midi_send unused_host_sender
#define main original_dinghy_main
#include "dinghy.c"
#undef main
#undef midi_send

static unsigned lock;
static uint32_t irq_save(void){assert(!lock);lock=1;return 0;}
static void irq_restore(uint32_t old){assert(!old && lock);lock=0;}
static struct {unsigned config,suspended;} usb;
static const char *feedback;
static void panel_feedback(const char *s){feedback=s;}
#define MDMA_TARGET 1
#include "endpoint.h"

static void fault_cases(void)
{
    ble_clock_leader=1;usb_clock_service(0);
    ble_clock_begin(&ble_clock_state,1,1,0,120,0,10);
    ble_clock_begin(&ble_clock_state,1,1,1,120,256,20);
    ble_clock_bar(&ble_clock_state,0,120);
    fm1_ms=19;usb_clock_service(0);assert(mo_w==mo_r);
    usb_clock_volume(6,63);usb_clock_volume(2,128);assert(mo_w==mo_r);
    for(unsigned i=0;i<200;i++)usb_clock_volume(3,71);
    assert(mo_w-mo_r==MQ/2 && midi_out_q[mo_r%MQ]==0x4707b30b);
    mo_r=mo_w;
    fm1_ms=20;mo_w=mo_r+MQ-1;usb_clock_service(0);
    assert(!ble_clock_leader && mo_w-mo_r==MQ-1); /* no half Start */
    mo_r=mo_w;
    for(unsigned kind=0;kind<6;++kind){
        if(kind==5)mo_r=mo_w=UINT32_MAX-1;
        ble_clock_leader=1;usb_clock_service(0);
        ble_clock_begin(&ble_clock_state,1,1,0,120,0,10);
        ble_clock_begin(&ble_clock_state,1,1,1,120,256,20);
        ble_clock_bar(&ble_clock_state,0,120);
        fm1_ms=20;usb_clock_service(0);
        assert(mo_w-mo_r==2 && midi_out_q[mo_r%MQ]==0xfa0f && midi_out_q[(mo_r+1)%MQ]==0xf80f);
        if(kind!=5)mo_r=mo_w;
        if(kind==5){
            /* The host has not consumed even the downbeat. Never queue
             * a second pulse behind it, including across counter wrap. */
            ble_clock_advance(&ble_clock_state,1000);
            fm1_ms=39;usb_clock_service(0);assert(ble_clock_leader);
            fm1_ms=40;usb_clock_service(0);
            assert(mo_w-mo_r==3 && midi_out_q[(mo_r+2)%MQ]==0xfc0f);
        }else if(kind==0){
            usb_midi_session_end();usb.suspended=1;midi_send(0x90,60,80);
            assert(mo_r==mo_w);usb.suspended=0;usb_midi_session.ended=0;
            usb_clock_service(1);
            assert(!strcmp(feedback,"CHECK PEER STOP") && mo_r==mo_w);
        }else{
            if(kind==1)ble_clock_leader=0;
            if(kind==2){ble_clock_advance(&ble_clock_state,1000);fm1_ms=50;}
            if(kind==3){ble_clock_advance(&ble_clock_state,20000);assert(ble_clock_state.fault);}
            if(kind==4)fm1_ms=171;
            usb_clock_service(0);
            assert(mo_w-mo_r==1 && midi_out_q[mo_r%MQ]==0xfc0f);
        }
        assert(!ble_clock_leader && !ble_clock_peer);
        usb_clock_service(0);usb_midi_session_end();assert(mo_r==mo_w);
        usb_midi_session.ended=0;usb_clock_service(0);
        assert(!ble_clock_leader && !ble_clock_peer);
    }
}

int main(int argc,char **argv)
{
    assert(argc==2);
    unsigned bpm=atoi(argv[1]);
    panel_defaults();groove_publish();
    usb.config=1;mo_r=mo_w=UINT32_MAX-1;
    qa_source=0;ble_clock_leader=1;groove_enabled=0;
    groove_command=(groove_command&~255u)|bpm;
    groove_edits[active_city].bpm=bpm;
    const uint32_t origin=UINT32_MAX-128;
    fm1_ms=origin;usb_clock_service(0);
    int32_t out[512]={0};app_audio(out,256);
    assert(ble_clock_state.armed);groove_enabled=GROOVE_DRUMS;
    const unsigned span=44100u*240u/bpm;
    for(unsigned frame=0;frame<=span;){
        unsigned n=span-frame>256?256:span-frame;
        const unsigned at=frame*1000/44100;
        fm1_ms=origin+at;
        if(!n){groove_enabled=0;n=256;}
        memset(out,0,sizeof out);app_audio(out,n);
        for(unsigned t=at;t<=(frame+n)*1000/44100;++t){
            fm1_ms=origin+t;usb_clock_service(0);
            assert(ble_clock_leader && !feedback);
            while(mo_r!=mo_w)printf("%u %08x\n",t,midi_out_q[mo_r++%MQ]);
        }
        frame+=n;
    }
    fault_cases();
}
