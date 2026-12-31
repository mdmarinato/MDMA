// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#if MDMA_BLE_INTEROP_LAB
#include "mdma_ble.h"
#endif
/* The BLE IRQ is the only producer. A full queue or a lost link must
 * release exactly the notes this source delivered, never USB or TRS. */
enum { LE_QUEUE = 64 };
static uint32_t le_packets[LE_QUEUE];
static volatile uint32_t le_write,le_read;
static volatile uint32_t le_overflow;
uint32_t mdma_ble_overflows(void){return le_overflow;}
static volatile uint8_t le_reset;
static uint8_t le_notes[16][16];
static unsigned le_release;
#if MDMA_BLE_INTEROP_LAB
static uint8_t le_ended;
#endif
static void le_abort(void){le_reset=1;}
static void le_receive(uint32_t pkt)
{
    unsigned status=(pkt>>8)&255;
    if(le_reset || status<128 || (status>=240 && status!=248 && status!=250 &&
            status!=251 && status!=252))return;
    if((pkt&0x80800000u)!=0)return;
    uint32_t w=le_write;
    if(w-le_read>=LE_QUEUE){++le_overflow;le_abort();return;}
    le_packets[w&(LE_QUEUE-1)]=pkt;
    RING_PUBLISH();
    le_write=w+1;
}
int mdma_ble_get(uint8_t *st,uint8_t *d1,uint8_t *d2)
{
    if(le_reset){
        le_read=le_write;
        le_release=sizeof le_notes;
#if MDMA_BLE_INTEROP_LAB
        le_ended=1;
#endif
        RING_PUBLISH();
        le_reset=0;
    }
    while(le_release){
        unsigned i=le_release-1;
        uint8_t *bank=&le_notes[i/16][i%16];
        if(!*bank){le_release--;continue;}
        unsigned bit=0;
        while(!(*bank&(1u<<bit)))bit++;
        *bank&=~(1u<<bit);
        *st=0x80u+i/16;*d1=(i%16)*8+bit;*d2=0;
        return 3;
    }
#if MDMA_BLE_INTEROP_LAB
    if(le_ended){le_ended=0;return MDMA_BLE_SESSION_END;}
#endif
    uint32_t r=le_read;
    if(r==le_write)return 0;
    RING_PUBLISH();
    uint32_t pkt=le_packets[r&(LE_QUEUE-1)];
    RING_PUBLISH();
    le_read=r+1;
    *st=pkt>>8;*d1=pkt>>16;*d2=pkt>>24;
    uint8_t *held=&le_notes[*st&15][*d1/8];
#if MDMA_BLE_INTEROP_LAB
    if((*st&240)==176 && *d1==123)
        for(unsigned i=0;i<16;++i)le_notes[*st&15][i]=0;
    else if((*st&240)==144 && *d2)*held|=1u<<(*d1%8);
#else
    if((*st&240)==144 && *d2)*held|=1u<<(*d1%8);
#endif
    else if((*st&240)==128 || (*st&240)==144)*held&=~(1u<<(*d1%8));
    return 3;
}
