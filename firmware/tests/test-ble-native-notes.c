// SPDX-License-Identifier: GPL-3.0-only
/* Native advanced panel/voice engine, extracted actual main-loop dispatch,
 * real BLE input/output rings and pinned BLE-MIDI codec. Hardware is fake. */
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
#define MDMA_CREATIVE_UI_TEST 1
#define mdma_ble_get fixture_panel_get
#define mdma_ble_overflows fixture_panel_overflows
#define mdma_ble_note fixture_panel_note
#define main panel_suite
#include "test-panel.c"
#undef main
#undef mdma_ble_get
#undef mdma_ble_overflows
#undef mdma_ble_note
#include "ble_midi.c"
#include "../src/mdma_ble_input.h"
#include "../src/mdma_ble_output.h"
#include "../src/mdma_usb_midi_session.h"

static struct {unsigned ch;} set;
static unsigned usb_messages;
static uint32_t usb_packet;
static int input_source;
static uint8_t input_st,input_a,input_b;
static int midi_get(uint8_t *st,uint8_t *a,uint8_t *b)
{
    const int source=input_source;
    if(source){*st=input_st;*a=input_a;*b=input_b;input_source=0;}
    return source;
}
static void midi_send(uint8_t st,uint8_t a,uint8_t b)
{
    ++usb_messages;
    usb_packet=st|(uint32_t)a<<8|(uint32_t)b<<16;
}
static void mdma_ble_note(uint8_t st,uint8_t a,uint8_t b){le_tx_note(st,a,b,fm1_ms);}
static void deck_link_usb_lost(void){}
#include "mdma-native-dispatch.h"

static struct ble_midi_dec decoder;
static uint16_t received_ts;
static void rx(void *ctx,uint32_t pkt,uint16_t ts)
{
    (void)ctx;received_ts=ts;le_receive(pkt);
}

void mdma_fixture_setup(void)
{
    panel_defaults();groove_publish();set.ch=0;
    le_tx_state(1);usb_messages=0;
}
int mdma_fixture_feed(const uint8_t *p,unsigned n,uint32_t ms)
{
    fm1_ms=ms;
    if(!ble_midi_dec(&decoder,p,n,rx,0))return 0;
    midi_in();return 1;
}
unsigned mdma_fixture_timestamp(void){return received_ts;}
void mdma_fixture_other(unsigned source,uint8_t st,uint8_t a,uint8_t b)
{
    assert(source==1 || source==2);
    input_source=source;input_st=st;input_a=a;input_b=b;midi_in();
}
void mdma_fixture_filter(unsigned channel){set.ch=channel;}
void mdma_fixture_manual(unsigned id,unsigned layer,unsigned note)
{key_press(id,layer,note,100+note);}
void mdma_fixture_future_owner(unsigned channel,unsigned layer,unsigned note)
{key_press(midi_key_id(channel,note),layer,note,100+note);}
int mdma_fixture_held(unsigned channel,unsigned note)
{
    const unsigned id=midi_key_id(channel,note);
    for(unsigned i=0;i<key_used;++i)if(key_stack[i].id==id)return 1;
    return 0;
}
unsigned mdma_fixture_gate(unsigned layer){return key_gate[layer];}
unsigned mdma_fixture_drum(void)
{
    assert(key_in!=key_out);
    assert(key_hits[key_out].layer==0);
    const unsigned note=key_hits[key_out].key;
    keys_audio();
    assert(drum_source==note%6);
    return drum_source;
}
unsigned mdma_fixture_voice_owner(void){return voice.gate?voice.source:0;}
void mdma_fixture_clock_role(unsigned follow)
{
    qa_source=follow?3:0;ble_clock_leader=!follow;
    qa_running=0;qa_ticks=qa_clock_count=qa_beat_count=0;
    qa_ready_mask=GROOVE_DRUMS|GROOVE_BASS;groove_enabled=follow?0:qa_ready_mask;
}
unsigned mdma_fixture_ticks(void){return qa_ticks;}
unsigned mdma_fixture_layers(void){return groove_enabled;}
unsigned mdma_fixture_running(void){return qa_running;}
unsigned mdma_fixture_usb_messages(void){return usb_messages;}
int mdma_fixture_output_empty(void){uint32_t p,t;return !le_tx_peek(&p,&t);}
void mdma_fixture_local(uint8_t st,uint8_t a,uint8_t b,uint32_t ms)
{fm1_ms=ms;local_midi_send(st,a,b);}
int mdma_fixture_clock_send(uint8_t st,uint32_t ms){return le_tx_send(st,0,0,ms);}
unsigned mdma_fixture_notify(uint8_t *out,unsigned capacity)
{
    uint32_t pkt,ms;
    struct ble_midi_enc encoder={0};
    ble_midi_enc_begin(&encoder,out,capacity);
    while(le_tx_peek(&pkt,&ms)){
        if(ble_midi_enc_add(&encoder,pkt,ms)!=1)break;
        le_tx_pop();
    }
    return ble_midi_enc_len(&encoder);
}
void mdma_fixture_abort(void){le_abort();midi_in();}
void mdma_fixture_overload(void)
{
    for(unsigned i=0;i<=LE_QUEUE;++i)le_receive(0x643c9109);
    midi_in();
}
unsigned mdma_fixture_overflow(void){return mdma_ble_overflows();}
