/* SPDX-License-Identifier: MPL-2.0 */
/* Local PCM receiver. The foreground owns write_at and the audio interrupt
 * owns read_at. No allocation, networking or waiting in the render. */
#pragma once
#include <stdint.h>

#ifdef MDMA_NATIVE_PCM_FRAMES
#if !defined(MDMA_NATIVE_ONLY_LAB) || !defined(MDMA_NATIVE_FULL_RECORD_LAB)
#error Wider PCM ring requires the native-only full-record lab
#endif
#if MDMA_NATIVE_PCM_FRAMES!=12288 && MDMA_NATIVE_PCM_FRAMES!=14336 && MDMA_NATIVE_PCM_FRAMES!=16384
#error Native PCM frame capacity must be 12288, 14336 or 16384
#endif
#if MDMA_NATIVE_PCM_FRAMES==16384 && defined(MDMA_NATIVE_INGEST_CAP) && MDMA_NATIVE_INGEST_CAP==16384
#error This lab budget cannot combine both largest rings
#endif
enum { AUDIO_PORT=49152, FRAMES=MDMA_NATIVE_PCM_FRAMES, START_FRAMES=2048 };
#else
enum { AUDIO_PORT=49152, FRAMES=12288, START_FRAMES=2048 };
#endif
typedef struct { int16_t l, r; } Frame;
static Frame samples[FRAMES] __attribute__((aligned(4),section(".pool")));
/* Counters wrap modulo 2^32. The physical slot wraps independently after
 * the configured ring size. Only the foreground publishes the slot and counter. */
static volatile uint32_t write_at, read_at, write_slot;
static volatile unsigned primed;
#ifdef MDMA_NATIVE_RADIO_LAB
#include "mdma_native_pcm_diag.h"
_Static_assert(2*START_FRAMES==MDMA_NATIVE_PRIME_FRAMES,"native prebuffer contract");
static volatile unsigned native_eof;
static uint32_t native_epoch,native_write_base,native_read_base;
static volatile NativePcmReport native_pcm_report;
#endif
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

#ifdef MDMA_NATIVE_RADIO_LAB
static int audio_write(const uint8_t *p,uint32_t n)
#else
static void audio_write(const uint8_t *p,uint32_t n)
#endif
{
    const uint32_t w=write_at, count=n/4u, slot=write_slot;
#ifdef MDMA_NATIVE_RADIO_LAB
    if(count>FRAMES || w-read_at>FRAMES-count)return 0;
#else
    if(count>FRAMES || w-read_at>FRAMES-count)return;
#endif
    /* Network PCM and FM-1 both use little-endian signed stereo PCM16. */
    _Static_assert(sizeof(Frame)==4,"PCM frame layout");
    const uint32_t first=count<FRAMES-slot?count:FRAMES-slot;
    memcpy(samples+slot,p,first*4u);
    if(first<count)memcpy(samples,p+first*4u,(count-first)*4u);
    uint32_t mask=plat_lock();
    write_slot=slot+count>=FRAMES?slot+count-FRAMES:slot+count;
    write_at=w+count;
    plat_unlock(mask);
#ifdef MDMA_NATIVE_RADIO_LAB
    return 1;
#endif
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

/* Both taps run after the network mixer on the same DAC interrupt. A
 * valid zero is silence, while a missing frame invalidates the entire take.
 * Preserve the downbeat offset until the selected tap reaches that frame. */
static void input_frame(unsigned valid,int l,int r)
{
    if(!valid){capture_source_lost();return;}
    if(input_remaining)--input_remaining;
    if(bar_armed){
        if(!bar_start || --bar_start)return;
        bar_armed=0;
    }
    clip_process(CREATIVE_CAPTURE,&l,&r,128,128);
}

void mdma_bt_input_frame(unsigned valid,int16_t l,int16_t r)
{
    if(mdma_bt_taking())input_frame(valid,l,r);
}

void mdma_usb_input_frame(uint32_t epoch,unsigned valid,int16_t l,int16_t r)
{
    if(!mdma_usb_taking())return;
    if(!input_started){input_epoch=epoch;input_started=1;input_preroll=0;}
    input_frame(valid && epoch==input_epoch,l,r);
}

static void listen_set(int enabled)
{
    if (listening==1) plat_net_udp_close(AUDIO_PORT);
    uint32_t mask=plat_lock();
    if(!capture_input)capture_source_lost();
#ifdef MDMA_NATIVE_RADIO_LAB
    if(listening==3){
        native_pcm_report.accepted=write_at-native_write_base;
        native_pcm_report.played=read_at-native_read_base;
        native_pcm_report.discarded=write_at-read_at;
        native_pcm_report.finished=native_eof;
        native_pcm_report.active=0;
    }
#endif
    read_at=write_at;
    phase=primed=source_ip=listening=0;
#ifdef MDMA_NATIVE_RADIO_LAB
    native_eof=0;
#endif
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
#ifdef MDMA_NATIVE_RADIO_LAB
    }else if((listening==0 || listening==2) && size<=8192 && !(size&3)){
#else
    }else if(listening!=1 && size<=8192 && !(size&3)){
#endif
        last_packet=plat_ms();
        listening=2;
        audio_write(data,size);
    }
}

/* Experimental owner seam, enabled by host or explicitly gated target lab.
 * No additional PCM ring, no sockets or decoder in this compilation. All
 * calls are foreground-only and must be serialized with other producers.
 * The caller owns transport cancellation and timeout policy. */
#ifdef MDMA_NATIVE_RADIO_LAB
static uint32_t native_radio_begin(void)
{
    if(listening || hub_active())return 0;
    listen_set(0);
    if(++native_epoch==0)++native_epoch;
    last_packet=plat_ms();
    uint32_t mask=plat_lock();
    native_write_base=write_at;native_read_base=read_at;
    native_pcm_report=(NativePcmReport){.epoch=native_epoch,.active=1};
    listening=3;plat_unlock(mask);
    return native_epoch;
}
/* 1 = all bytes accepted, 0 = retry after ring drains, -1 = invalid/stale. */
static int native_radio_write(uint32_t epoch,const uint8_t *data,uint32_t size)
{
    if(listening!=3 || native_eof || !epoch || epoch!=native_epoch || !data || !size || size>8192 || (size&3))return -1;
    if(!audio_write(data,size))return 0;
    last_packet=plat_ms();
    return 1;
}
/* Only authenticated HTTP/TLS completion plus drained decoder may declare
 * finite EOF. A final burst smaller than prebuffer must still be audible. */
static inline int native_radio_finish(uint32_t epoch)
{
    if(listening!=3||!epoch||epoch!=native_epoch)return 0;
    uint32_t mask=plat_lock();native_eof=1;plat_unlock(mask);
    return 1;
}
static inline int native_radio_report(uint32_t epoch,NativePcmReport *out)
{
    if(!out||!epoch||epoch!=native_epoch)return 0;
    uint32_t mask=plat_lock();
    *out=native_pcm_report;
    if(listening==3){
        out->accepted=write_at-native_write_base;out->played=read_at-native_read_base;
        out->finished=native_eof;
    }
    plat_unlock(mask);return 1;
}
/* User-facing live source snapshot, not a reservation or a guarantee
 * that a whole take will finish. The existing capture owner still
 * validates its input and retires any incomplete take on source loss. */
static inline int native_radio_capture_ready(uint32_t epoch)
{
    uint32_t mask=plat_lock();
    int ready=epoch&&epoch==native_epoch&&listening==3&&primed&&
              read_at!=write_at&&!native_eof;
    plat_unlock(mask);return ready;
}
static int native_radio_stop(uint32_t epoch)
{
    if(listening!=3 || !epoch || epoch!=native_epoch)return 0;
    listen_set(0);
    return 1;
}
#endif

static unsigned prepare_clip_block(int playing)
{
    unsigned sequence=capture_pending || chop_active?0:sample_pattern.mode;
    if(playing){
        if(clip.sequenced!=sequence)clip.gate=0;
        if(bar.frames){
            if(clip.sequenced!=sequence)session_trigger(&clip_env,session_mod[0]);
            clip.sequenced=sequence;
        }
        else clip_region(sequence);
    }
    return sequence;
}

void mdma_network_mix(int32_t *lr, uint32_t n, uint32_t gain)
{
    /* A disabled transport may skip its mixer entirely. Never concatenate
     * samples across that gap, even while waiting for the downbeat. */
    if(capture_pending && capture_input){
        if(input_remaining && !input_preroll)capture_source_lost();
        else{
            /* Do not shift a requested downbeat to accommodate startup. */
            if(bar_start)input_preroll=0;
            else if(input_preroll)--input_preroll;
            input_remaining=n;
        }
    }
    int playing=creative_playing(creative_state());
    unsigned at=event.at;
    event.at=0;
    unsigned armed_at=0;
    if(!capture_pending || !capture_input){
        armed_at=bar_start;
        bar_start=0;
    }
    unsigned sequence=prepare_clip_block(playing);
#ifdef MDMA_CLIP_INSERT
    int process=mdma_clip_post_begin(playing);
#endif
    if(!listening && !playing)return;
    const int modulate=session_enabled(session_mod[0]);
    if(!modulate && playing){
        if(sequence && clip_env.release)clip.gate=0;
        session_bypass(&clip_env,session_mod[0]);
    }
    static unsigned sample_gain=64,bar_level=128;
    const unsigned sample_target=mdma_session_muted?0:64;
    int tone=clip_control[CREATIVE_TONE]+1;
    int wet=clip_control[CREATIVE_MIX];
    if(wet==127)wet=128;
    if(gain>4096)gain=4096;
    uint32_t r=read_at, fill=write_at-r;
    uint32_t slot=write_slot+FRAMES-fill;
    if(slot>=FRAMES)slot-=FRAMES;
    /* The browser sends one block every 46 ms. Keep a full block in
     * reserve to absorb Wi-Fi jitter and avoid restarting at every edge. */
#ifdef MDMA_NATIVE_RADIO_LAB
    const int native=listening==3;
#else
    const int native=0;
#endif
    const int radio=listening==2 || native;
    unsigned target=radio?2*START_FRAMES:START_FRAMES;
    const int level=radio?(int)((mdma_radio_level*4096u+50u)/100u):4096;
    /* An idle/stopped stream starts at its selected level, including mute. */
    if(radio && !primed)radio_gain=level;
    int heard_gain=radio_gain;
    const int attenuate=radio && (heard_gain!=4096 || level!=4096);
#ifdef MDMA_NATIVE_RADIO_LAB
    if(listening&&!primed&&(fill>=target||(native&&native_eof&&fill))){
        primed=1;
        if(native&&native_pcm_report.primes!=UINT32_MAX)++native_pcm_report.primes;
    }
#else
    if (listening && !primed && fill>=target) primed=1;
#endif
    /* The DAC clock and sender drift independently. Slowly steer the read
     * rate around 44.1 kHz, without duplicating or skipping whole packets. */
    int correction=((int)fill-(int)target)/4;
    if (correction>256) correction=256;
    if (correction< -256) correction= -256;
    /* Native PCM already uses the DAC rate; producer backpressure handles pacing. */
    uint32_t step=native?65536u:65510+correction;
    unsigned peak=0;
    for (uint32_t i=0; i<n; ++i) {
        int l=0,right=0;
        if (!primed || fill<(native?1u:2u)) {
            /* Only a running stream can leave a stale interpolation tail. */
            if(primed){
#ifdef MDMA_NATIVE_RADIO_LAB
                if(native&&!native_eof&&native_pcm_report.underruns!=UINT32_MAX)++native_pcm_report.underruns;
#endif
                r+=fill;
                phase=primed=0;
            }
            if(capture_pending && !capture_input)capture_source_lost();
            if(!playing){
                /* Loss can restore the previous take mid-block. Let the
                 * normal insert path start on this very frame. */
                if(!creative_playing(creative_state()))break;
                armed_at=0;
                sequence=prepare_clip_block(1);
            }
        }else{
            Frame a=samples[slot], b=native?a:samples[slot+1==FRAMES?0:slot+1];
            int f=(int)(phase>>2);
            l=a.l+((b.l-a.l)*f>>14);
            right=a.r+((b.r-a.r)*f>>14);
            phase+=step;
            slot+=phase>>16;
            if(slot>=FRAMES)slot-=FRAMES;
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
            else if(!capture_pending && !chop_active && clip_mode==CREATIVE_LOOP && bar.frames &&
                    (bar.offset<64 || bar.frames-bar.offset<=64))
                bar_rewind();
        }
        if(at==i+1 && sequence && creative_playing(clip_mode)){
            if(!event.hit && clip.gate && session_mod[0][3])
                session_release(&clip_env,session_time(session_mod[0][3]));
            else clip.gate=event.hit;
            if(event.hit){
                if(bar.frames)session_trigger(&clip_env,session_mod[0]);
                clip.level=event.level;
                if(!bar.frames){
                    clip.slice=event.slice;clip.pitch=event.pitch;
                    clip_restart();
                    clip_region(sequence);
                }
            }
        }
        /* Capture the source before Radio gain. The finished clip is a
         * separate strip: gain, filter, inserts and mute never alter Radio. */
        unsigned mode=creative_state();
        if(mode==CREATIVE_CAPTURE && !capture_input)clip_process(mode,&l,&right,128,128);
        if(attenuate){
            const int delta=level-heard_gain;
            heard_gain+=delta>16?16:delta< -16?-16:delta;
            l=l*heard_gain>>12;
            right=right*heard_gain>>12;
        }
        if(creative_playing(mode)){
            /* The take can complete inside a block. Apply its inserts from sample one. */
            if(!playing){
                playing=1;
                sequence=prepare_clip_block(1);
                if(bar.frames && sequence)bar_level=0;
                tone=clip_control[CREATIVE_TONE]+1;
#ifdef MDMA_CLIP_INSERT
                process=mdma_clip_post_begin(1);
#endif
            }
            int clip_l=0,clip_r=0;
            int clip_wet=wet;
            if(bar.frames && (sequence || bar_level!=128)){
                const unsigned target=sequence?(clip.gate?clip.level+(clip.level==127):0):128;
                bar_level=session_mute_step(bar_level,target);
                clip_wet=clip_wet*(int)bar_level>>7;
            }
            clip_process(mode,&clip_l,&clip_r,clip_wet,tone);
            if(modulate){
                int scale=session_gain(&clip_env,session_mod[0]);
                clip_l=clip_l*scale>>15;
                clip_r=clip_r*scale>>15;
            }
            if(sequence && clip_env.release && (!modulate || (!clip_env.env && !clip_env.gain)))clip.gate=0;
#ifdef MDMA_CLIP_INSERT
            if(process)mdma_clip_post_frame(&clip_l,&clip_r);
#endif
            if(sample_gain!=64 || sample_target!=64){
                sample_gain=session_mute_step(sample_gain,sample_target);
                clip_l=clip_l*(int)sample_gain>>6;
                clip_r=clip_r*(int)sample_gain>>6;
            }
            l+=clip_l;right+=clip_r;
        }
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
