// SPDX-License-Identifier: GPL-3.0-only
/* Compile with the pinned fm1-audio-router/src/bt/ble include directory. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "ble_midi.c"
#define MDMA_RADIO 1
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
#include "../src/mdma_ble_input.h"
#if MDMA_BLE_INTEROP_LAB
#include "../src/mdma_ble_output.h"
#endif
static void emit(void *ctx,uint32_t pkt,uint16_t ts)
{
    (void)ctx;(void)ts;
    le_receive(pkt);
}
static void expect(uint8_t st,uint8_t d1,uint8_t d2)
{
    uint8_t a,b,c;
    assert(mdma_ble_get(&a,&b,&c)==3);
    assert(a==st && b==d1 && c==d2);
}
#if MDMA_BLE_INTEROP_LAB
/* Use the same encoder consumed by the real ATT notification path and
 * the same decoder used by incoming MIDI. */
static void test_tx(void)
{
    uint32_t pkt,ms;
    le_tx_note(0x90,60,100,1);
    assert(!le_tx_peek(&pkt,&ms)); /* opt-in + subscription */
    le_tx_state(1);
    le_tx_volume(6,100,8190);
    le_tx_volume(1,128,8190);
    assert(!le_tx_send(0xb1,74,50,8190));
    le_tx_volume(1,71,8190);
    le_tx_note(0x90,60,100,8191);
    le_tx_note(0x80,60,0,8192);
    le_tx_note(0x92,65,99,8193);
    le_tx_note(0xf8,0,0,8194); /* not a local note */
    le_tx_note(0x90,128,100,8194);
    unsigned count=0;
    struct ble_midi_enc enc={0};
    struct ble_midi_dec dec={0};
    uint8_t out[20];
    ble_midi_enc_begin(&enc,out,sizeof out);
    while(le_tx_peek(&pkt,&ms)){
        assert(ble_midi_enc_add(&enc,pkt,ms)==1);
        le_tx_pop();
        ++count;
    }
    assert(count==4);
    assert(ble_midi_dec(&dec,out,ble_midi_enc_len(&enc),emit,0));
    expect(0xb1,7,71);expect(0x90,60,100);expect(0x80,60,0);expect(0x92,65,99);
    for(unsigned i=0;i<100;i++)le_tx_volume(1,50,8195);
    assert(le_tx_write-le_tx_read==LE_TX_QUEUE/2 && !le_tx_recovery);
    while(le_tx_peek(&pkt,&ms))le_tx_pop();
    /* Already emitted notes get channel-scoped panic on overflow; queued
     * events are discarded, no further data accepted until panic clears. */
    for(unsigned n=0;n<=LE_TX_QUEUE;++n)le_tx_note(0x90,61,80,8200+n);
    le_tx_note(0x93,70,100,8300);
    assert(le_tx_peek(&pkt,&ms) && pkt==0x007bb00b && ms==8200+LE_TX_QUEUE);
    le_tx_pop();
    assert(le_tx_peek(&pkt,&ms) && pkt==0x007bb20b);
    le_tx_pop();
    assert(!le_tx_peek(&pkt,&ms));
    le_tx_note(0x91,69,80,8400);
    assert(le_tx_peek(&pkt,&ms) && pkt==0x50459109 && ms==8400);
    le_tx_state(0);
    assert(!le_tx_peek(&pkt,&ms));
    le_tx_state(1);
    assert(!le_tx_peek(&pkt,&ms)); /* no events from previous subscriber */
    le_tx_note(0x91,69,0,8500);
    assert(le_tx_peek(&pkt,&ms) && pkt==0x00459109);
    le_tx_pop();
    assert(!le_tx_peek(&pkt,&ms));
    le_tx_state(0);
    le_abort();
    expect(0x82,65,0);
    uint8_t st,d1,d2;
    assert(mdma_ble_get(&st,&d1,&d2)==MDMA_BLE_SESSION_END);
}
#endif

int main(void)
{
    struct ble_midi_dec dec={0};
    uint8_t st,a,b;
    uint8_t notes[]={0x80,0x80,0x91,60,100,61,95,0x82,0x91,60,0,
                     0x83,0xb1,74,99,0x84,0xf8,0x85,0x9f,127,120};
    assert(ble_midi_dec(&dec,notes,sizeof notes,emit,0));
    expect(0x91,60,100);expect(0x91,61,95);expect(0x91,60,0);
    expect(0xb1,74,99);expect(0xf8,0,0);expect(0x9f,127,120);
    le_abort();
    expect(0x8f,127,0);expect(0x81,61,0);
#if MDMA_BLE_INTEROP_LAB
    assert(mdma_ble_get(&st,&a,&b)==MDMA_BLE_SESSION_END);
#endif
    assert(!mdma_ble_get(&st,&a,&b));
    for(unsigned i=0;i<500;i++){
        le_receive(0x7f389009);
        expect(0x90,56,127);
        for(unsigned j=0;j<=LE_QUEUE;j++)le_receive(0x4f499009);
        assert(mdma_ble_overflows()==i+1);
        expect(0x80,56,0);

#if MDMA_BLE_INTEROP_LAB
        assert(mdma_ble_get(&st,&a,&b)==MDMA_BLE_SESSION_END);
#endif
        assert(!mdma_ble_get(&st,&a,&b));
    }
    le_receive(0x7fff9009);le_receive(0xff7f9009);le_receive(0x0000f004);
    assert(!mdma_ble_get(&st,&a,&b));
#if MDMA_BLE_INTEROP_LAB
    le_receive(0x643c9109);expect(0x91,60,100);
    le_receive(0x007bb10b);expect(0xb1,123,0);
    le_abort();
    assert(mdma_ble_get(&st,&a,&b)==MDMA_BLE_SESSION_END);
    assert(!mdma_ble_get(&st,&a,&b));
    test_tx();
    uint32_t pkt,ms;
    le_tx_state(1);
    assert(le_tx_send(0xfa,0,0,9000));
    assert(le_tx_peek(&pkt,&ms) && pkt==0xfa0f);le_tx_pop();
    assert(le_tx_send(0xf8,0,0,9000));
    assert(le_tx_peek(&pkt,&ms) && pkt==0xf80f);le_tx_pop();
    le_tx_note(0x93,60,100,9001);le_tx_pop();
    for(unsigned i=0;i<=LE_TX_QUEUE;++i)le_tx_note(0x93,60,100,9020);
    assert(le_tx_peek(&pkt,&ms) && pkt==0xfc0f);le_tx_pop();
    assert(le_tx_peek(&pkt,&ms) && pkt==0x007bb30b);le_tx_pop();
    assert(!le_tx_peek(&pkt,&ms));
    le_tx_state(0);
    puts("BLE MIDI RX/TX codec, running status, clock, CC, disconnect and overload passed");
#else
    puts("BLE MIDI input, running status, clock, CC, disconnect and overload passed");
#endif
}
