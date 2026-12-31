// SPDX-License-Identifier: GPL-3.0-only
#pragma once
/* USB-only leader. Reuse the sample-offset producer from mdma_ble_clock.h.
 * The foreground owns this state. The caller holds the IRQ lock for a
 * bounded handoff, never while waiting for an endpoint or an event. */
typedef struct {
    uint32_t last_pulse;
    uint8_t running,first;
} UsbClockTx;

enum { USB_CLOCK_OK, USB_CLOCK_DISARM, USB_CLOCK_STOP_UNCONFIRMED };

static unsigned usb_clock_handoff(UsbClockTx *tx,BleClockLeader *clock,
    int selected,int ready,uint32_t now,unsigned available,void (*send)(uint8_t))
{
    if(!ready || !selected || clock->fault ||
       (tx->running && ble_clock_silent(now,tx->last_pulse)))goto stop;
    /* USB-MIDI 1.0 cannot represent future timestamps. A Start and its
     * downbeat are admitted together, or neither is admitted. */
    for(unsigned i=0;i<2 && clock->read!=clock->write;i++){
        const BleClockEvent *head=&clock->events[clock->read&(BLE_CLOCK_QUEUE-1)];
        if((int32_t)(now-head->ms)<0)break;
        if(head->status!=0xfc && now-head->ms>8u)goto stop;
        if(head->status==0xfa){
            if(tx->running || clock->write-clock->read<2 || available<2 || i)goto stop;
            const BleClockEvent *tick=&clock->events[(clock->read+1)&(BLE_CLOCK_QUEUE-1)];
            if(tick->status!=0xf8 || tick->frame!=head->frame || tick->ms!=head->ms)goto stop;
            tx->running=tx->first=1;
        }else if(head->status==0xf8){
            if(!tx->running || (!tx->first && now-tx->last_pulse<8u))goto stop;
            tx->first=0;tx->last_pulse=now;
        }else if(head->status==0xfc){
            if(!tx->running || !available)goto stop;
            tx->running=0;
        }else goto stop;
        if(!available)goto stop;
        --available;
        send(head->status);
        ++clock->read;
    }
    return USB_CLOCK_OK;
stop:
    ble_clock_reset(clock);
    const int announced=tx->running;
    tx->running=tx->first=0;
    if(announced){
        if(!ready || !available)return USB_CLOCK_STOP_UNCONFIRMED;
        send(0xfc);
    }
    return USB_CLOCK_DISARM;
}
