// SPDX-License-Identifier: GPL-3.0-only
/* Compile with the pinned fm1-audio-router/src/bt/ble include directory. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "ble_midi.c"
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
#include "../src/mdma_ble_input.h"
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
    assert(!mdma_ble_get(&st,&a,&b));
    for(unsigned i=0;i<500;i++){
        le_receive(0x7f389009);
        expect(0x90,56,127);
        for(unsigned j=0;j<=LE_QUEUE;j++)le_receive(0x4f499009);
        assert(mdma_ble_overflows()==i+1);
        expect(0x80,56,0);
        assert(!mdma_ble_get(&st,&a,&b));
    }
    le_receive(0x7fff9009);le_receive(0xff7f9009);le_receive(0x0000f004);
    assert(!mdma_ble_get(&st,&a,&b));
    puts("BLE MIDI input, running status, clock, CC, disconnect and overload passed");
}
