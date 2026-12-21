/* SPDX-License-Identifier: MPL-2.0 */
/* Local PCM receiver. The foreground owns write_at and the audio interrupt
 * owns read_at. No allocation, networking or waiting in the render. */
#pragma once
#include <stdint.h>

enum { AUDIO_PORT=49152, FRAMES=8192, START_FRAMES=2048 };
typedef struct { int16_t l, r; } Frame;
static Frame samples[FRAMES] __attribute__((aligned(4),section(".pool")));
static volatile uint32_t write_at, read_at;
static volatile unsigned primed;
static uint32_t phase, source_ip, last_packet;
static volatile unsigned listening;
volatile unsigned mdma_radio_level=100,mdma_radio_peak;
static int radio_gain=4096;

#define MDMA_CREATIVE_IMPLEMENTATION
#include "mdma_creative.h"
#undef MDMA_CREATIVE_IMPLEMENTATION

/* A stopped source must not replay a partial burst after a pause. */
static void listen_expire(uint32_t now)
{
    if(source_ip && now-last_packet>=250u && (read_at!=write_at || primed || now-last_packet>=2000u)){
        uint32_t mask=plat_lock();
        read_at=write_at;
        phase=primed=0;
        plat_unlock(mask);
        if(now-last_packet>=2000u)source_ip=0;
    }
}

static void audio_write(const uint8_t *p,uint32_t n)
{
    uint32_t w=write_at;
    if (w-read_at>FRAMES-n/4u) return;
    for (uint32_t i=0; i<n; i+=4) {
        samples[w++ & (FRAMES-1)] = (Frame){
            (int16_t)(p[i] | p[i+1]<<8), (int16_t)(p[i+2] | p[i+3]<<8)};
    }
    /* Publish only complete frames. Both contexts run on the same CPU. */
    uint32_t mask=plat_lock();
    write_at=w;
    plat_unlock(mask);
}

static void receive_audio(void *ctx, uint32_t ip, uint16_t port, const uint8_t *p,
                          uint32_t n, int64_t stamp)
{
    (void)ctx; (void)port; (void)stamp;
    if (listening!=1 || !ip || !p || !n || n>512 || (n&3u)) return;
    uint32_t now=plat_ms();
    listen_expire(now);
    if (source_ip && source_ip!=ip && now-last_packet<2000) return;
    source_ip=ip;
    last_packet=now;
    audio_write(p,n);
}

static void listen_set(int enabled)
{
    if (listening==1) plat_net_udp_close(AUDIO_PORT);
    uint32_t mask=plat_lock();
    if(clip_mode==CREATIVE_CAPTURE){
        clip_mode=CREATIVE_LIVE;
        bar.frames=bar.follow=bar_armed=bar_start=0;
    }
    clip.tone[0]=clip.tone[1]=0;
    read_at=write_at;
    phase=primed=source_ip=listening=0;
    mdma_radio_peak=0;
    plat_unlock(mask);
    if (enabled) listening=plat_net_udp_open(AUDIO_PORT,receive_audio,0)==0;
}

/* HTTP and UDP never own the ring together. A zero-length write discards
 * the old station on Stop, disconnect, or a change of source. */
void hub_audio(const uint8_t *data,uint32_t size)
{
    if(!size){
        if(listening==2)listen_set(0);
    }else if(listening!=1 && size<=8192 && !(size&3)){
        last_packet=plat_ms();
        listening=2;
        audio_write(data,size);
    }
}

void mdma_network_mix(int32_t *lr, uint32_t n, uint32_t gain)
{
    const int playing=creative_playing(clip_mode);
    unsigned at=event.at;
    event.at=0;
    const unsigned armed_at=bar_start;
    bar_start=0;
    unsigned sequence=bar.frames || chop_active?0:sample_pattern.mode;
    if(playing && !bar.frames){
        if(clip.sequenced!=sequence)clip.gate=0;
        clip_region(sequence);
    }
#ifdef MDMA_CLIP_INSERT
    const int process=mdma_clip_post_begin(playing);
#endif
    if(!listening && !playing)return;
    const int tone=clip_control[CREATIVE_TONE]+1;
    int wet=clip_control[CREATIVE_MIX];
    if(wet==127)wet=128;
    const int effects=clip_mode!=CREATIVE_LIVE || tone!=128;
    if(gain>4096)gain=4096;
    uint32_t r=read_at, fill=write_at-r;
    /* The browser sends one block every 46 ms. Keep a full block in
     * reserve to absorb Wi-Fi jitter and avoid restarting at every edge. */
    const int radio=listening==2;
    unsigned target=radio?2*START_FRAMES:START_FRAMES;
    const int level=radio?(int)((mdma_radio_level*4096u+50u)/100u):4096;
    /* An idle/stopped stream starts at its selected level, including mute. */
    if(radio && !primed)radio_gain=level;
    int heard_gain=radio_gain;
    const int attenuate=radio && (heard_gain!=4096 || level!=4096);
    if (listening && !primed && fill>=target) primed=1;
    /* The DAC clock and sender drift independently. Slowly steer the read
     * rate around 44.1 kHz, without duplicating or skipping whole packets. */
    int correction=((int)fill-(int)target)/4;
    if (correction>256) correction=256;
    if (correction< -256) correction= -256;
    uint32_t step=65510+correction;
    unsigned peak=0;
    for (uint32_t i=0; i<n; ++i) {
        int l=0,right=0;
        if (!primed || fill<2) {
            phase=primed=0;
            if(!creative_playing(clip_mode)){
                if(clip_mode==CREATIVE_CAPTURE && bar.frames && !bar_armed && bar.progress){
                    clip_mode=CREATIVE_LIVE;bar.frames=bar.follow=0;
                }
                break;
            }
        }else{
            Frame a=samples[r & (FRAMES-1)], b=samples[(r+1) & (FRAMES-1)];
            int f=(int)(phase>>2);
            l=a.l+((b.l-a.l)*f>>14);
            right=a.r+((b.r-a.r)*f>>14);
            phase+=step;
            r+=phase>>16;
            fill-=phase>>16;
            phase&=65535;
            if(radio){
                unsigned left=l<0?-l:l, right_peak=right<0?-right:right;
                if(left>peak)peak=left;
                if(right_peak>peak)peak=right_peak;
            }
        }
        if(armed_at==i+1){
            if(bar_armed)bar_armed=0;
            else if(clip_mode==CREATIVE_LOOP && bar.frames &&
                    (bar.offset<64 || bar.frames-bar.offset<=64))
                bar_rewind();
        }
        if(at==i+1 && sequence && creative_playing(clip_mode)){
            clip.gate=event.hit;
            if(clip.gate){
                clip.slice=event.slice;clip.pitch=event.pitch;clip.level=event.level;
                clip_restart();
                clip_region(sequence);
            }
        }
        /* Attenuate only the live Radio contribution, never a stored clip
         * or raw frames written by Sample capture. Ramp changes over <=256 frames. */
        if(attenuate){
            const int delta=level-heard_gain;
            heard_gain+=delta>16?16:delta< -16?-16:delta;
            if(clip_mode==CREATIVE_CAPTURE){
                clip_process(CREATIVE_CAPTURE,&l,&right,wet,tone);
                l=l*heard_gain>>12;
                right=right*heard_gain>>12;
            }else{
                l=l*heard_gain>>12;
                right=right*heard_gain>>12;
                if(effects)clip_process(clip_mode,&l,&right,wet,tone);
            }
        }else if(effects)clip_process(clip_mode,&l,&right,wet,tone);
#ifdef MDMA_CLIP_INSERT
        if(process)mdma_clip_post_frame(&l,&right);
#endif
        l=lr[2*i]+((l*(int)gain)>>12);
        right=lr[2*i+1]+((right*(int)gain)>>12);
        lr[2*i]=l>32767?32767:l< -32768?-32768:l;
        lr[2*i+1]=right>32767?32767:right< -32768?-32768:right;
    }
    if(radio){
        radio_gain=heard_gain;
        /* Like the layer meters, measure the source after its level and
         * before MASTER. Never include Sample, USB playback or Bluetooth. */
        mdma_radio_peak=(((peak*(unsigned)heard_gain)>>12)*gain)>>12;
    }
    read_at=r;
}
