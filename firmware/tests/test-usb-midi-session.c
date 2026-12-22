/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include "mdma_usb_midi_session.h"

#define USB_NOTE 0x64309009u
#define USB_START 0x0000fa0fu
#define TRS_OFF 0x00308018u
#define USB_NEW 0x65409109u

static UsbMidiSession session;
static uint32_t ring[8], read, write, packet;
static void put(uint32_t value){assert(write-read<8);ring[write++%8]=value;}
static int take(void)
{
    int got;
    do got=usb_midi_step(&session,ring,8,&read,write,&packet);
    while(got==USB_MIDI_DISCARD);
    return got;
}

int main(void)
{
    read=write=UINT32_MAX-1;
    put(USB_NOTE);put(TRS_OFF);put(USB_START);
    usb_midi_end(&session,write);
    put(USB_NEW);
    assert(take()==USB_MIDI_SESSION_END);
    assert(take()==2 && packet==TRS_OFF);
    assert(take()==1 && packet==USB_NEW);
    assert(!take() && read==write);

    put(USB_NOTE);usb_midi_end(&session,write);
    put(USB_START);put(TRS_OFF);usb_midi_end(&session,write);
    assert(take()==USB_MIDI_SESSION_END);
    assert(take()==2 && packet==TRS_OFF);
    assert(!take() && read==write);
    usb_midi_end(&session,write);
    assert(take()==USB_MIDI_SESSION_END && !take());
    assert(!session.stale && read==write);
    puts("USB MIDI session boundary: isolated TRS, old notes and START, fresh USB and counter wrap passed");
}
