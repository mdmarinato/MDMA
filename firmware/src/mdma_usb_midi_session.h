/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MDMA_USB_MIDI_SESSION_H
#define MDMA_USB_MIDI_SESSION_H
#include <stdint.h>

enum { USB_MIDI_SESSION_END=-1, USB_MIDI_DISCARD=-2 };
typedef struct {
    volatile uint32_t boundary;
    volatile uint8_t ended;
    uint32_t stale;
} UsbMidiSession;

/* A loss installs a boundary in the shared MIDI ring without touching TRS.
 * Updates and dequeue steps are serialized against the USB timer ISR. */
static inline void usb_midi_end(UsbMidiSession *s,uint32_t write)
{
    s->boundary=write;
    s->ended=1;
}

static inline int usb_midi_step(UsbMidiSession *s,const uint32_t *ring,unsigned size,
                                volatile uint32_t *read,uint32_t write,uint32_t *packet)
{
    const uint32_t r=*read;
    if(s->ended){
        s->stale=s->boundary-r; /* unsigned across wrap; no more than a full ring */
        s->ended=0;
        return USB_MIDI_SESSION_END;
    }
    if(r==write)return 0;
    *packet=ring[r%size];
    *read=r+1;
    const int trs=(*packet&0xf0u)!=0;
    if(s->stale){
        --s->stale;
        if(!trs)return USB_MIDI_DISCARD;
    }
    return trs?2:1;
}
#endif
