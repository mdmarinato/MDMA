// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>

/* One FM-1 audio IRQ producer and one foreground consumer on the same core.
 * The owner must hold the audio IRQ while changing stream state. Keep this
 * queue separate from the receiver until the link and its DMA have stopped. */
enum { BT_OUT_CAPACITY=1024, BT_OUT_BLOCK=128 };
struct mdma_bt_out {
    volatile uint32_t read,write,dropped;
    volatile uint8_t running;
    int16_t samples[BT_OUT_CAPACITY][2];
};

static inline void mdma_bt_out_reset(struct mdma_bt_out *q,int streaming)
{
    q->running=0;
    q->write=q->read=q->dropped=0;
    __asm__ volatile("" ::: "memory");
    q->running=streaming!=0;
}

/* Called after MASTER, before the Q15 -> I2S conversion. Leave local
 * playback untouched. Drop an entire render block on foreground stalls. */
static inline void mdma_bt_out_capture(struct mdma_bt_out *q,const int32_t *mix,uint32_t frames)
{
    if(!q->running || !frames)return;
    uint32_t w=q->write;
    if(frames>BT_OUT_CAPACITY-(w-q->read)){q->dropped++;return;}
    for(uint32_t i=0;i<frames;i++){
        int16_t *d=q->samples[(w+i)&(BT_OUT_CAPACITY-1u)];
        for(unsigned ch=0;ch<2;ch++){
            int32_t x=*mix++;
            d[ch]=(int16_t)(x>32767?32767:x< -32768?-32768:x);
        }
    }
    __asm__ volatile("" ::: "memory");
    q->write=w+frames;
}

/* Feed exactly one SBC frame per poll. The pinned router's bt_audio_feed
 * consumes Q15 in 32-bit words and returns zero when the link has stopped.
 * Give the caller control of the scratch storage and its placement. */
static inline int mdma_bt_out_poll(struct mdma_bt_out *q,int32_t scratch[2*BT_OUT_BLOCK],
                                   int (*feed)(const int32_t *,uint32_t))
{
    uint32_t r=q->read;
    if(!q->running || q->write-r<BT_OUT_BLOCK)return 0;
    __asm__ volatile("" ::: "memory");
    for(unsigned i=0;i<BT_OUT_BLOCK;i++){
        const int16_t *s=q->samples[(r+i)&(BT_OUT_CAPACITY-1u)];
        scratch[2*i]=s[0];
        scratch[2*i+1]=s[1];
    }
    __asm__ volatile("" ::: "memory");
    q->read=r+BT_OUT_BLOCK;
    if(feed(scratch,BT_OUT_BLOCK))return 1;
    q->running=0;
    return -1;
}
