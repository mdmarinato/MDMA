/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>

/* Host capture only. The speaker buffer remains untouched.
 * One mode is sampled per 256-frame interrupt, before the eight UAC taps. */
enum { USB_STEREO, USB_MONO, USB_LEFT, USB_RIGHT, USB_SWAP, USB_MUTE, USB_ROUTES };
static volatile unsigned usb_route;
static unsigned usb_choice;

static const int32_t *usb_capture_pair_block(const int32_t *src,unsigned mode)
{
    static int32_t block[64];
    if(mode==USB_STEREO)return src;
    for(unsigned i=0;i<64;i+=2){
        int32_t l=src[i],r=src[i+1];
        switch(mode){
        case USB_MONO:l=r=(l+r)/2;break;
        case USB_LEFT:r=l;break;
        case USB_RIGHT:l=r;break;
        case USB_SWAP:l=src[i+1];r=src[i];break;
        default:l=r=0;break;
        }
        block[i]=l;block[i+1]=r;
    }
    return block;
}
