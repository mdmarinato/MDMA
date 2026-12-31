/* SPDX-License-Identifier: GPL-3.0-only */
/* MDMA for the M-VAVE FM-1 by mdmarinato, built on Dinghy.
 * The display and panel run on the main thread. The audio interrupt uses
 * fixed-point arithmetic. See the pinned Dinghy docs/API.md and RULES.md. */
static volatile unsigned idle_ok;
static void app_idle(void);
static void access_drain(void);
#define LCD_IDLE app_idle                       /* while the screen's DMA runs: MIDI in (platform.c) */
#define APP_NAME "MDMA"
#if !defined(DINGHY_HOST) && !BOARD_SMK37
#define MDMA_PANEL_LCD
#define MDMA_TARGET
#include "mdma_capture.h"
#include "mdma_bluetooth_tx.h"
/* Three RGB565 bands aligned to both 40-row DMA and 16-row mirror tiles. */
#define MDMA_BAND_ROWS 80u
#define CV_MAX (240u * MDMA_BAND_ROWS)
#endif
#include "platform.c"
#include "mdma_ble.h"
#include "mdma_midi_monitor.h"
#include "mdma_creative.h"
#include <stdbool.h>
#if BOARD_SMK37
#include "smk_wheel.h"
#endif

/* ---- the sound (runs in the audio ISR: keep it short, no flash, no screen) */
static struct {
    uint32_t inc;
    bool gate;
    uint8_t note, source;
} voice;
static volatile uint32_t bend_q16 = 65536;

enum { LEAD_CUTOFF_DEFAULT = 14, LEAD_CUTOFF_LAST = 32 };
static int32_t lead_cutoff_position = LEAD_CUTOFF_DEFAULT;

static void lead_cutoff_turn(int32_t detents)
{
    int32_t position = lead_cutoff_position;
    if (detents < -position) position = 0;
    else if (detents > LEAD_CUTOFF_LAST - position) position = LEAD_CUTOFF_LAST;
    else position += detents;
    lead_cutoff_position = position;
}

#if (MDMA_BLE_INTEROP_LAB || MDMA_USB_LEAD_LAB) && (defined(MDMA_TARGET) || defined(MDMA_BLE_CLOCK_HOST_TEST))
#include "mdma_ble_clock.h"
static BleClockLeader ble_clock_state;
static volatile uint8_t ble_clock_peer;
#endif
#include "mdma_groove.c"

#if defined(MDMA_PANEL_LCD) || defined(MDMA_BLE_CLOCK_HOST_TEST)
static volatile uint32_t mdma_audio_frame;
#endif
static void app_audio(int32_t *out, uint32_t n)
{
#if defined(MDMA_PANEL_LCD) || defined(MDMA_BLE_CLOCK_HOST_TEST)
    mdma_audio_frame+=n;
#endif
#if (MDMA_BLE_INTEROP_LAB || MDMA_USB_LEAD_LAB) && (defined(MDMA_TARGET) || defined(MDMA_BLE_CLOCK_HOST_TEST))
    const unsigned clock_bpm=playing_city==active_city?(groove_command&255u):groove_edits[playing_city].bpm;
    ble_clock_begin(&ble_clock_state,ble_clock_leader && !qa_source,ble_clock_peer,
             groove_enabled
#if MDMA_NETWORK
             || sample_pattern.solo
#endif
             ,clock_bpm,mdma_audio_frame-n,fm1_ms);
#endif
#ifdef MDMA_PANEL_LCD
#if MDMA_NETWORK
    creative_transport(qa_source?qa_running:(groove_enabled || sample_pattern.solo));
#endif
    /* The platform already zeroed this buffer. Never skip a note release,
     * transport event, load recovery or a delay/reverb tail. */
    if (!voice.gate && !groove_enabled &&
#if MDMA_NETWORK
        !sample_pattern.solo &&
#endif
        !preview_kit() && !groove_sounding && !key_pending &&
        !qa_source && !tail_frames && !audio_lite && !groove_remaining){
        vocal_render(out,n);
        if(scope_active)scope_capture(out,n);
        if(mod_mask)mod_advance(0,n);
        if(router_meter_active){
            router_peak[0]=router_peak[1]=peak_hold=0;
            for(unsigned i=0;i<LAYER_COUNT;i++)panel_pcm_peaks[i]=0;
        }
        return;
    }
#endif
    lead_hand_pitch = (uint32_t)(((uint64_t)voice.inc * bend_q16) >> 16);
#ifndef MDMA_PANEL_LCD
    lead_hand_brightness = (lead_cutoff_position - LEAD_CUTOFF_DEFAULT) * 1024;
#endif
    groove_audio(out, n, voice.gate);
#if (MDMA_BLE_INTEROP_LAB || MDMA_USB_LEAD_LAB) && (defined(MDMA_TARGET) || defined(MDMA_BLE_CLOCK_HOST_TEST))
    if(ble_clock_state.active)ble_clock_advance(&ble_clock_state,n);
#endif
}

/* ---- notes (main loop) */
static const uint32_t INC_C9[12] = {            /* MIDI 120..131 (C9..B9); lower octaves shift right */
    815363807u, 863847862u, 915214929u, 969636441u, 1027294024u, 1088380105u,
    1153098554u, 1221665363u, 1294309365u, 1371273005u, 1452813141u, 1539201906u};
static uint32_t last_note = 255;

static void play_from(uint32_t note, uint32_t vel, unsigned source)
{
    if (note > 127u || !vel) return;
    voice.note = (uint8_t)note;
    voice.source = (uint8_t)source;
    voice.inc = INC_C9[note % 12u] >> (10u - note / 12u);
    voice.gate = true;
    last_note = note;
}
static void stop_from(uint32_t note, unsigned source)
{
    if (voice.note == note && voice.source == source) voice.gate = false;
}

static void play(uint32_t note, uint32_t vel) { play_from(note, vel, 0); }
static void stop(uint32_t note) { stop_from(note, 0); }
static int quiet(void)
{
#ifdef MDMA_PANEL_LCD
    if(vocal_active || sample_pattern.solo || creative_state()!=CREATIVE_LIVE)return 0;
#endif
    return !voice.gate && !groove_enabled && !groove_sounding;
}

/* ---- the screen: the name, the last note big, the keyboard with what sounds, the octave */
#define C_ACC RGB(180, 140, 255)                /* lilac, as the logo */
#define C_KEY RGB(210, 210, 210)
#define C_OFF RGB(90, 90, 90)
#define KEY0 53u                                /* key 0 = F3 */
static int black(uint32_t note) { return (0x54Au >> (note % 12u)) & 1u; }

static void draw_note(void)
{
    static const char *const NAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    char s[8] = "-";
    if (last_note < 128u) {
        const char *p = NAME[last_note % 12u];
        uint32_t i = 0;
        while (*p) s[i++] = *p++;
        if (last_note >= 12u) s[i++] = (char)('0' + last_note / 12u - 1u);
        s[i] = 0;
    }
    draw_text_box(0, 82, 240, &FONT_L, s, C_WHITE, 1);
}

static void draw_keys(uint32_t lit)             /* bit k: key k sounds */
{
    uint32_t k, w = 0;
    cv_begin(240, 56, C_BLACK);
    for (k = 0; k < 27u; k++)                   /* 16 white keys of 14 px from x = 8 */
        if (!black(KEY0 + k)) {
            cv_rect(8 + (int32_t)w * 14, 0, 13, 56, lit >> k & 1u ? C_ACC : C_KEY);
            w++;
        }
    for (k = 0, w = 0; k < 27u; k++)            /* the black ones on the line between two white */
        if (black(KEY0 + k))
            cv_rect(8 + (int32_t)w * 14 - 5, 0, 9, 34, lit >> k & 1u ? C_ACC : C_BLACK);
        else
            w++;
    cv_blit(0, 140);
}

static void draw_status(int32_t oct, uint32_t ch)
{
    char s[24] = "OCT +0  MIDI OMNI";
    s[4] = oct < 0 ? '-' : '+';
    s[5] = (char)('0' + (oct < 0 ? -oct : oct));
    if (ch) {
        s[13] = 'C'; s[14] = 'H'; s[15] = (char)(ch < 10u ? ' ' : '1'); s[16] = (char)('0' + ch % 10u);
    }
    draw_text_box(0, 212, 240, &FONT_S, s, C_OFF, 1);
}

static void draw_midi(uint32_t src, uint32_t bpm, uint32_t running)   /* where notes came from last, the clock */
{
    char s[32] = "", *p = s;
    const char *a = src == 2u ? "TRS IN" : src == 1u ? "USB IN" : "";
    while (*a) *p++ = *a++;
    if (bpm) {
        if (p != s) { *p++ = ' '; *p++ = ' '; }
        a = running ? "CLOCK " : "clock ";
        while (*a) *p++ = *a++;
        if (bpm >= 100u) *p++ = (char)('0' + bpm / 100u);
        *p++ = (char)('0' + bpm / 10u % 10u);
        *p++ = (char)('0' + bpm % 10u);
        a = " BPM";
        while (*a) *p++ = *a++;
    }
    *p = 0;
    draw_text_box(0, 120, 240, &FONT_S, s, C_OFF, 1);
}

/* ---- MIDI in: from the main loop, and from app_idle while the screen draws (idle_ok) */
static struct { uint8_t oct, ch; } set = {0, 0};   /* what survives a power-off (add yours, up to SECTOR_MAX bytes) */
static uint32_t midi_src, clk_n, clk_t0, clk_bpm, clk_run, clk_beat_ms;

static unsigned qa_clock_count;

#ifdef MDMA_PANEL_LCD
static void panel_show(void);
#endif

static void qa_midi(uint32_t src, uint8_t st, uint8_t d1, uint8_t d2)
{
    if ((st & 0xF0u)==0xB0u && (st&15u)<6 && d2<=127) {
        if(d1>119 || qa_save_pending)return;
        static const uint8_t standard[]={7,10,74,71,91,94,93,95};
        int control=-1;
        if(learn_armed){
            for(unsigned i=0;i<8;i++)if(learned_cc[i]==d1+1)learned_cc[i]=0;
            learned_cc[learn_target]=d1+1;
            learn_armed=false;
        }
        for(unsigned i=0;i<8;i++){
            if(standard[i]==d1 && control<0)control=i;
            if(learned_cc[i]==d1+1)control=i;
        }
        if(control>=0){
            const unsigned layer=st&15u;
            uint8_t *row=control<4?panel_mix[active_city][layer]:panel_fx[active_city][layer];
            row[control%4]=d2;
            panel_publish_layer(layer);
#ifdef MDMA_PANEL_LCD
            panel_show();
#endif
        }
    }
    if (!qa_source || src != qa_source || qa_save_pending) return;
#if MDMA_BLE_INTEROP_LAB || MDMA_USB_LEAD_LAB
    if(st==0xFAu || st==0xFBu || st==0xFCu)qa_measured_bpm=0;
#endif
    if(st==0xFAu || st==0xFBu)clock_previous_gap=0;
    if(st==0xFAu)clock_gap_max=clock_jitter_max=clock_gaps=0;
    if (st == 0xFAu) {
        qa_ticks = 0;
        qa_clock_count = qa_beat_count = 0;
        ++qa_start_serial;
        qa_last_clock = fm1_ms;
        qa_clock_seen = true;
        qa_running = 1;
        groove_enabled = qa_ready_mask;
    } else if (st == 0xFBu) {
        qa_beat_count = 0;
        qa_last_clock = fm1_ms;
        qa_clock_seen = true;
        qa_running = 1;
        groove_enabled = qa_ready_mask;
    } else if (st == 0xFCu) {
        qa_running = 0;
        groove_enabled = 0;
    } else if (st == 0xF8u) {
#if MDMA_BLE_INTEROP_LAB || MDMA_USB_LEAD_LAB
        if(!qa_running)return;
        qa_measure_pulse();
        qa_last_clock=fm1_ms;
        qa_clock_seen=true;
#else
        if(qa_running && qa_clock_seen && qa_beat_count)clock_measure(fm1_ms-qa_last_clock);
        qa_last_clock = fm1_ms;
        qa_clock_seen = true;
        if (qa_beat_count == 24) {
            const uint32_t elapsed = fm1_ms - qa_beat_clock;
            if (elapsed >= 250 && elapsed <= 1000) qa_external_bpm = 60000u / elapsed;
            qa_beat_count = 0;
        }
        if (!qa_beat_count++) qa_beat_clock = fm1_ms;
#endif
        if (qa_running && qa_clock_count++ % 6u == 0) ++qa_ticks;
    }
}

/* A confirmed end of the USB session is not a MIDI message. Preserve
 * manual, TRS and BLE ownership, and never resume an external clock by F8. */
#ifdef MDMA_PANEL_LCD
static void deck_link_usb_lost(void);
#endif
static void midi_usb_session_lost(void)
{
#ifdef MDMA_PANEL_LCD
    deck_link_usb_lost();
#endif
    key_release_midi_channels(1,16);
    if(voice.source>=1 && voice.source<=16)voice.gate=false;
    monitor_message(1,0xff,0,0,fm1_ms);
    if(qa_source==1){
        if(qa_running)qa_running=groove_enabled=0;
        qa_clock_seen=false;
        /* Keep the substep phase for explicit Continue, just as after Stop.
         * Only Start (or selecting a new clock source) resets position. */
        qa_beat_count=0;
    }
}

#if MDMA_BLE_INTEROP_LAB
/* The BLE receiver has released its tracked notes before this boundary.
 * Also clear any BLE-owned voices and clock, never USB/TRS/manual ownership. */
static void midi_ble_session_lost(void)
{
    key_release_midi_channels(33,16);
    if(voice.source>=33 && voice.source<=48)voice.gate=false;
    monitor_message(3,0xff,0,0,fm1_ms);
    if(qa_source==3){
        if(qa_running)qa_running=groove_enabled=0;
        qa_clock_seen=false;
        qa_beat_count=0;
    }
}

/* Only explicit local-output sites call this. Incoming MIDI is never echoed. */
static void local_midi_send(uint8_t st,uint8_t d1,uint8_t d2)
{
    midi_send(st,d1,d2);
    mdma_ble_note(st,d1,d2);
}
#else
#define local_midi_send midi_send
#endif

#if MDMA_BLE_INTEROP_LAB && defined(MDMA_TARGET)
/* Foreground only. ISR produces sample-timed transport events; the existing
 * idle callback also services this handoff during LCD DMA. */
static void ble_clock_service(void)
{
    static uint32_t seen_epoch,last_sent;
    static uint8_t sent_running;
    const uint32_t epoch=mdma_ble_tx_epoch();
    const unsigned ready=mdma_ble_tx_ready();
    if(epoch!=seen_epoch || ready!=ble_clock_peer){
        uint32_t lock=irq_save();
        ble_clock_reset(&ble_clock_state);
        ble_clock_peer=ready;
        irq_restore(lock);
        seen_epoch=epoch;
        sent_running=0;
    }
    if(!ready)return;
    if(!ble_clock_leader){
        /* Leaving the role never sends a Start that was still queued. Stop
         * an already announced peer even if the next render is delayed. */
        if(sent_running || ble_clock_state.read!=ble_clock_state.write || ble_clock_state.fault){
            uint32_t lock=irq_save();
            ble_clock_reset(&ble_clock_state);
            irq_restore(lock);
            if(sent_running && !mdma_ble_realtime(0xfc,fm1_ms))mdma_ble_clock_abort();
            sent_running=0;
            seen_epoch=mdma_ble_tx_epoch();
        }
        return;
    }
    if(ble_clock_state.fault || (sent_running && ble_clock_silent(fm1_ms,last_sent))){
        uint32_t lock=irq_save();
        ble_clock_reset(&ble_clock_state);
        irq_restore(lock);
        mdma_ble_clock_abort();
        sent_running=0;
        seen_epoch=mdma_ble_tx_epoch();
        return;
    }
    BleClockEvent event;
    while(ble_clock_pop(&ble_clock_state,&event)){
        if(ble_clock_stale(fm1_ms,event.ms) || !mdma_ble_realtime(event.status,event.ms)){
            uint32_t lock=irq_save();
            ble_clock_reset(&ble_clock_state);
            irq_restore(lock);
            mdma_ble_clock_abort();
            sent_running=0;
            seen_epoch=mdma_ble_tx_epoch();
            break;
        }
        if(event.status==0xfa)sent_running=1;
        else if(event.status==0xfc)sent_running=0;
        last_sent=fm1_ms;
    }
}

#endif

#if MDMA_USB_LEAD_LAB && defined(MDMA_TARGET)
#include "mdma_usb_clock.h"
static void usb_clock_volume(unsigned layer,uint8_t level)
{
    const uint32_t lock=irq_save();
    if(layer<6 && level<128 && mo_w-mo_r<MQ/2)midi_send(0xb0u|layer,7,level);
    irq_restore(lock);
}
static void usb_clock_send(uint8_t status){midi_send(status,0,0);}
static void panel_feedback(const char *message);
static void usb_clock_service(int lost)
{
    static UsbClockTx tx;
    static uint32_t pending_end;
    static int pending;
    if(!ble_clock_leader && !ble_clock_peer && !tx.running)return;
    const uint32_t lock=irq_save();
    const int ready=!lost && usb.config && !usb.suspended && !usb_midi_session.ended;
    const unsigned space=MQ-(mo_w-mo_r);
    const uint32_t before=mo_w;
    /* mo_r advances when the endpoint takes a packet from the ring.
     * Do not queue another due pulse behind one still in software. */
    if(pending && (int32_t)(mo_r-pending_end)>=0)pending=0;
    if(pending && ble_clock_state.read!=ble_clock_state.write){
        const BleClockEvent *event=&ble_clock_state.events[ble_clock_state.read&(BLE_CLOCK_QUEUE-1)];
        if(event->status==0xf8 && (int32_t)(fm1_ms-event->ms)>=0)ble_clock_state.fault=1;
    }
    const unsigned result=usb_clock_handoff(&tx,&ble_clock_state,
        ble_clock_leader && !qa_source,ready,fm1_ms,space,usb_clock_send);
    if(!tx.running)pending=0;
    else if(mo_w!=before){pending_end=mo_w;pending=1;}
    const int fault=ble_clock_leader && result!=USB_CLOCK_OK;
    if(fault)ble_clock_leader=0;
    ble_clock_peer=ble_clock_leader && ready;
    irq_restore(lock);
    if(result==USB_CLOCK_STOP_UNCONFIRMED)panel_feedback("CHECK PEER STOP");
    else if(fault)panel_feedback("USB LEAD DISARMED");
}
#endif

static void midi_in(void)
{
#if MDMA_USB_LEAD_LAB && defined(MDMA_TARGET)
    usb_clock_service(0);
#elif MDMA_BLE_INTEROP_LAB && defined(MDMA_TARGET)
    ble_clock_service();
#endif
    uint8_t st, d1, d2;
    int src;
    while ((src = midi_get(&st, &d1, &d2)) != 0 ||
           (src = mdma_ble_get(&st, &d1, &d2)) != 0) { /* USB, TRS, BLE */
#if MDMA_BLE_INTEROP_LAB
        if(src==MDMA_BLE_SESSION_END){
            midi_ble_session_lost();
#ifdef MDMA_PANEL_LCD
            panel_show();
#endif
            continue;
        }
#endif
#ifdef MDMA_PANEL_LCD
        if(src==USB_MIDI_SESSION_END){
#if MDMA_USB_LEAD_LAB && defined(MDMA_TARGET)
            usb_clock_service(1);
#endif
            midi_usb_session_lost();
            panel_show();
            continue;
        }
#endif
        uint32_t ty = st & 0xF0u;
        monitor_message(src,st,d1,d2,fm1_ms);
        if(st<128 || (st<240 && (d1>127 || ((ty!=0xc0 && ty!=0xd0) && d2>127))))continue;
        qa_midi((uint32_t)src, st, d1, d2);
        if (st == 0xF8u) {                      /* clock: 24 a quarter note */
            if (clk_n % 24u == 0u) {
                if (clk_n) {
                    uint32_t ms = fm1_ms - clk_t0;   /* a quarter's length */
                    clk_bpm = ms ? (60000u + ms / 2u) / ms : 0;
                }
                clk_t0 = fm1_ms;
                clk_beat_ms = fm1_ms;
            }
            clk_n++;
            continue;
        }
        if (st == 0xFAu) { clk_run = 1; clk_n = 0; continue; }   /* START: the next clock is beat 1 */
        if (st == 0xFBu) { clk_run = 1; continue; }              /* CONTINUE */
        if (st == 0xFCu) { clk_run = 0; continue; }              /* STOP */
#if MDMA_BLE_INTEROP_LAB
        /* A BLE-owned release must survive a channel-filter change while
         * the note was held. No new attacks or control edits bypass it. */
        const bool ble_release=src==3 && (ty==0x80u || (ty==0x90u && !d2) ||
                                          (ty==0xB0u && d1==123));
        if (!ble_release && set.ch && (st & 15u) != set.ch - 1u) continue;
#elif MDMA_USB_LEAD_LAB
        const bool usb_release=src==1 && (ty==0x80u || (ty==0x90u && !d2) || (ty==0xB0u && d1==123));
        if(!usb_release && set.ch && (st&15u)!=set.ch-1u)continue;
#else
        if (set.ch && (st & 15u) != set.ch - 1u) continue;      /* not our channel */
#endif
        const unsigned source = 1u + ((unsigned)src - 1u) * 16u + (st & 15u);
        #ifdef MDMA_PANEL_LCD
#if MDMA_BLE_INTEROP_LAB
        if(ty==0xB0u && d1==123 && ((st&15u)<6 || src==3)){
            key_release_midi_channel(source);
            if(src==3 && voice.source==source)voice.gate=false;
#elif MDMA_USB_LEAD_LAB
        if(ty==0xB0u && d1==123 && ((st&15u)<6 || src==1)){
            key_release_midi_channel(source);
            if(src==1 && voice.source==source)voice.gate=false;
#else
        if(ty==0xB0u && d1==123 && (st&15u)<6){
            key_release_midi_channel(source);
#endif
            continue;
        }
        #if MDMA_NETWORK
        if((ty==0x90u || ty==0x80u) && (st&15u)==6 && !qa_save_pending &&
           creative_midi_chop(d1,ty==0x90u?d2:0)){
            midi_src=(uint32_t)src;
            continue;
        }
        #endif
        if((ty==0x90u||ty==0x80u) && (st&15u)<6){
            const unsigned id=midi_key_id(source,d1);
            if(ty==0x90u&&d2&&!qa_save_pending){
                const unsigned inc=INC_C9[d1%12u]>>(10u-d1/12u);
                key_press_velocity(id,st&15u,d1,tuned_inc(inc,d1),d2);midi_src=(uint32_t)src;
            }else key_release(id);
            continue;
        }
#endif
        if (ty == 0x90u && d2) { play_from(d1, d2, source); midi_src = (uint32_t)src; }
        else if (ty == 0x80u || ty == 0x90u) stop_from(d1, source);
    }
}
static void app_idle(void)
{
    if (idle_ok) {
        midi_in();
#ifdef MDMA_PANEL_LCD
        access_drain();
        /* A full 240x240 frame takes about 77 ms at 12 MHz. Drain the
         * station between strips without UI work or flash commits. */
#if MDMA_NETWORK
        extern void mdma_network_idle(void);
        mdma_network_idle();
#endif
        if (!fm1_lcd_done()) fm1_delay_us(20);
#endif
    }
}

#ifdef MDMA_PANEL_LCD
#include "mdma_save_probe.c"
#include "mdma_panel.c"
static void deck_link_usb_lost(void)
{
    mdma_link_disconnect(&deck_link);
}
static bool deck_link_usb_ready(void)
{
    return usb.up && usb.config && !usb.suspended;
}

/* Send only after button edges and USB-loss events were handled. */
static void deck_link_service(void)
{
    uint32_t flags=irq_save();
    if(!deck_link_focus() || qa_save_pending){
        mdma_link_disarm(&deck_link);
        usb_deck_cc=0;
    }else if(!deck_link_usb_ready()){
        mdma_link_disconnect(&deck_link);
        usb_deck_cc=0;
    /* Help is an overlay, not a focus change. Do not stage CC20 while
     * it owns the controls. A real USB loss above still locks K1. */
    }else if(glo_held || !deck_link.armed)usb_deck_cc=0;
    else if(deck_link.pending && !usb_deck_cc && fm1_ms-usb_deck_cc_at>=12u){
        usb_deck_cc_at=fm1_ms;
        usb_deck_cc=deck_link.pending;
    }
    deck_link.pending=0;
    irq_restore(flags);
}
#include "mdma_backup.c"
#include "mdma_splash.c"
#include "mdma_saver.h"

static void display_save_poll(void)
{
    if(safe_boot || !preferences_dirty(fm1_ms) ||
       net.active || net.save>0 || hub_active() || mdma_bt_busy() || mdma_ble_enabled() ||
       mdma_source_busy() || qa_save_pending || mdma_store_pending(&groove_store) ||
       !quiet() || !groove_save_ready || qa_running || take_active || fm1_in.notes ||
       fm1_in.buttons || creative_state()!=CREATIVE_LIVE || mdma_usb_alt)return;
    if(mdma_startup_save(display_seen,&preferences_seen)){
        display_error=true;
    }else{
        display_saved=display_seen;
        preferences_saved=preferences_seen;
        preferences_pending=false;
    }
    panel_show();
}
#endif

#if !defined(DINGHY_HOST) && !defined(MDMA_PANEL_LCD)
static void draw_audio_peak(uint32_t ticks)
{
    uint32_t us = ticks / FM1_TICKS_PER_US;
    char line[] = "AUDIO MAX 00000 US";
    if (us > 99999u) us = 99999u;
    for (int pos = 14; pos >= 10; --pos) {
        line[pos] = (char)('0' + us % 10u);
        us /= 10u;
    }
    draw_text_box(0, 52, 240, &FONT_S, line, C_OFF, 1);
}
#endif

static void app_main(void)
{
    uint32_t prev = 0, k, t_change = 0, dirty = 0;
#ifndef MDMA_PANEL_LCD
    uint32_t lit_drawn = ~0u, note_drawn = ~0u, status_drawn = ~0u, midi_drawn = ~0u;
#endif
#if !defined(DINGHY_HOST) && !defined(MDMA_PANEL_LCD)
    uint32_t perf_drawn=0, perf_checked_ms=0;
#endif
    uint8_t held[27] = {0};                     /* the note each key plays */
#if BOARD_SMK37
    static const uint8_t WHITE[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};   /* white key -> key */
    uint8_t pad_note[16] = {0}, ext_note[FM1_NKEY] = {0};
    smk_pw_t wheel = {0};
    smk_pad_events = 1;                         /* the pads as events (smk_pad_take): they play here, lit while they sound */
#endif
    set.oct = 0;
    set.ch = 0;
    groove_publish();
    panel_defaults();

#ifdef MDMA_PANEL_LCD
    /* Light the printed controls with the HAL's short pulse. The scanner
     * gives active keys priority and leaves the 27 note LEDs independent. */
    for(unsigned col=0;col<FM1_NCOL;++col)
        for(unsigned row=1;row<=4;++row)
            if((unsigned)FM1_KEYMAP[row][col]<KEY_LED(0))
                fm1_led_dim[col]|=1u<<row;
    qa_ready_mask = 0;
    /* Allow the key scanner to debounce HOME before reading any city.
     * Platform rescue on OCT- remains independent. */
    const uint32_t boot_at=fm1_ms;
    while(fm1_ms-boot_at<80u)fm1_wdt_feed();
    safe_boot=(fm1_in.buttons&(1u<<BTN_HOME))!=0;
    if(safe_boot){
        uint32_t released;
        (void)fm1_input_edges(&released);
        page=PAGE_LAB; lab_tab=LAB_SYSTEM;
    }
    save_probe_boot();groove_autosave_boot();
    const uint32_t splash_at=fm1_ms;
    bool splash=!safe_boot && groove_save_ready;
    vocal_compile(vocal_text);
    /* On the first boot of an older project, inherit the active city's
     * performance options without rewriting the project or its backups. */
    GlobalPreferences defaults=preferences_current();
    defaults.swing=city_swing[active_city];
    defaults.release=tempo_manual[active_city];
    defaults.bass=city_bass_alien[active_city];
    defaults.lead=city_lead_alien[active_city];
    int saved_display=safe_boot?MDMA_DISPLAY_UNSET:mdma_startup_load(&defaults);
    preferences_restore(&defaults,saved_display);
    if(splash && !silent_startup && !display_error && !fm1_in.buttons && !fm1_in.notes)
        vocal_send(SAY_BOOT,12);
#else
    lcd_fill(0, 0, 240, 240, C_BLACK);
    draw_text_box(0, 18, 240, &FONT_L, APP_NAME, C_ACC, 1);
    draw_text_box(0, 52, 240, &FONT_S, "FW  v" APP_VER, C_OFF, 1);
#endif

    for (;;) {
#ifdef MDMA_PANEL_LCD
        const uint32_t poll_started=fm1_ticks();
#endif
        uint32_t keys, down, up, rel, b, lit = 0, out_ch = set.ch ? set.ch - 1u : 0u;
        int32_t oct = (int8_t)set.oct;
#ifndef MDMA_PANEL_LCD
        uint32_t st;
        int32_t e;
#endif
        uint32_t base = (uint32_t)((int32_t)KEY0 + 12 * oct);
        platform_poll();
#if !defined(DINGHY_HOST) && !BOARD_SMK37
        mdma_bt_poll();
        mdma_source_poll();
        if(factory_reset_pending){
            idle_ok=0;
            panel_factory_reset_poll();
            (void)fm1_input_edges(&rel);
            panel_render();
            fm1_wdt_feed();
            continue;
        }
        if(hub_active())hub_theme(panel_skin,city_palette(active_city)->accent);
        network_poll();
        display_save_poll();
        bool touched=fm1_in.buttons || fm1_in.notes;
        for(unsigned i=0;i<FM1_NENC;++i)if(fm1_in.enc_steps[i])touched=true;
        arp_poll();
        static uint32_t seen_event[5];
        static uint8_t sent_note[5],sent_channel[5];
        for(unsigned lane=0;lane<5;++lane){
            static const uint8_t channels[]={1,3,2,5};
            unsigned ch=lane==4?arp_channel:channels[lane];
            uint32_t event=melody_midi_event[lane];
            bool enabled=lane==4 || ((groove_enabled & (1u<<ch))!=0 && !mix_break);
            if(seen_event[lane]!=event || (!enabled && sent_note[lane])){
                if(sent_note[lane])local_midi_send(0x80u|sent_channel[lane],sent_note[lane],0);
                sent_channel[lane]=ch;
                sent_note[lane]=enabled?(event&127u):0;
                if(sent_note[lane])local_midi_send(0x90u|ch,sent_note[lane],100);
                seen_event[lane]=event;
            }
        }
        if (!qa_save_pending) {
            panel_city_poll();
            if(touched)splash=false;
            /* The knob scan precedes the button edges. Treat EDIT and a
             * detent sampled together before routing either one. */
            if(!vocal_typing && mix_page() && (fm1_in.buttons&(1u<<BTN_EDIT)))panel_begin_edit();
            static bool fx_down;
            if(!vocal_typing && !fx_down && (fm1_in.buttons&(1u<<BTN_FX)) &&
               !(fm1_in.buttons&(1u<<BTN_GLO)))panel_begin_fx();
            fx_down=!!(fm1_in.buttons&(1u<<BTN_FX));
            panel_scan_knobs();
        }
#else
        if ((e=fm1_enc_take(ENC_KNOB1))!=0) lead_cutoff_turn(e);
#endif

        keys = fm1_in.notes;                    /* bit k: key k (0 = F3 .. 26 = G5) */
        down = keys & ~prev;
        up = prev & ~keys;
        prev = keys;
        for (k = 0; (down || up) && k < 27u; k++) { /* (a key stops the note it started: the octave may change meanwhile) */
#if BOARD_SMK37
            uint32_t vel = fm1_in.key_vel[SMK_KEY_F3 + k];   /* the SMK's keys feel the velocity */
#else
            uint32_t vel = 100;
#endif
#if !defined(DINGHY_HOST) && !BOARD_SMK37
            if(up>>k&1u){
                panel_seq_release(k);
                if(!black(KEY0+k)){
                    unsigned step=0;
                    for(unsigned key=0;key<k;key++)step+=!black(KEY0+key);
                    arp_keys&=~(1u<<step);
                    direct_keys&=~(1u<<step);
                }
            }
            if ((down >> k & 1u) && (glo_held || fx_picker))continue;
            if ((down >> k & 1u) && !qa_save_pending && page != PAGE_SAVE && panel_key(k)) continue;
            if ((down >> k & 1u) && !qa_save_pending && !black(KEY0 + k) &&
                (page == PAGE_SCL || (page==PAGE_PERF && arp_on) || (page == PAGE_SEQ && seq_layer != 4))) {
                unsigned step = 0;
                for (unsigned key = 0; key < k; ++key) step += !black(KEY0 + key);
                if(page==PAGE_PERF){arp_keys|=1u<<step;continue;}
                if (page == PAGE_SCL) {
                    if (step < 12) {
                        city_tonic[active_city] = (uint8_t)step;
                        groove_publish();
                        panel_show();
                    }
                    continue;
                }
                if(held_seq_step==16){
                    held_seq_step=step;held_seq_key=k;held_seq_lane=drum_lane;held_seq_slot=seq_current_slot();
                    held_seq_layer=seq_layer;held_seq_variation=layer_variation[active_city][seq_layer];
                    held_recorded=false;held_seq_city=active_city;held_seq_at=fm1_ms;shape_full=false;panel_show();
                }
                continue;
            }
#endif
            if (down >> k & 1u) {
                unsigned note = base + k;
#ifdef MDMA_PANEL_LCD
                if (!black(KEY0 + k)) {
                    unsigned degree = 0;
                    for (unsigned key = 0; key < k; ++key) degree += !black(KEY0 + key);
                    note = 24u + lead_scale_degree(degree, harmonic_controls);
                    if(qa_save_pending) continue;
                    const unsigned layer=page==PAGE_SEQ?seq_layer:selected_layer;
                    panel_play_key(k,layer,degree,note);
                    held[k]=(uint8_t)note;
                    local_midi_send(0x90u|out_ch,note,vel);
                    continue;
                }
#endif
                held[k] = (uint8_t)note;
                play(held[k], vel);
                local_midi_send(0x90u | out_ch, held[k], vel);
            }
            if ((up >> k & 1u) && held[k]) {
#ifdef MDMA_PANEL_LCD
                key_release(k);
#endif
                stop(held[k]); local_midi_send(0x80u | out_ch, held[k], 0); held[k]=0; }
        }
#if BOARD_SMK37
        while ((e = smk_extkey_take()) >= 0) {  /* the keys left and right of the FM-1's 27: key << 8 | velocity */
            uint32_t key = (uint32_t)e >> 8, vel = (uint32_t)e & 0x7Fu;
            if (key >= FM1_NKEY) continue;
            if (vel) { ext_note[key] = (uint8_t)(base + key - SMK_KEY_F3); play(ext_note[key], vel); local_midi_send(0x90u | out_ch, ext_note[key], vel); }
            else if (ext_note[key]) { stop(ext_note[key]); local_midi_send(0x80u | out_ch, ext_note[key], 0); ext_note[key] = 0; }
        }
        while ((e = smk_pad_take()) >= 0) {     /* a pad: hardware pad << 8 | velocity (0 = let go) */
            uint32_t pad = ((uint32_t)e >> 8) & 15u, vel = (uint32_t)e & 0x7Fu;
            uint32_t w = pad < 8u ? pad + 8u : pad - 8u;   /* bottom row = white keys 1-8, top row 9-16 */
            if (vel) { pad_note[pad] = (uint8_t)(base + WHITE[w]); play(pad_note[pad], vel); local_midi_send(0x90u | out_ch, pad_note[pad], vel); }
            else if (pad_note[pad]) { stop(pad_note[pad]); local_midi_send(0x80u | out_ch, pad_note[pad], 0); pad_note[pad] = 0; }
        }
        {
            int32_t bd = smk_pw_bend(&wheel, fm1_in.wheel[0], fm1_ms);   /* 1/4096 semitone */
            bend_q16 = (uint32_t)(65536 + (bd * 3785 >> 12) + (((bd * bd) >> 12) * 109 >> 12));   /* ~2^(s/12) */
        }
#endif

        b = fm1_input_edges(&rel);              /* buttons pressed since the last call (bit = button id) */
#if !defined(DINGHY_HOST) && !BOARD_SMK37
        b=panel_radio_chord(b,rel);
        const bool save_requested = !qa_save_pending && panel_buttons(b, rel);
        qa_save_pending = (mdma_store_pending(&groove_store) && !background_save) || save_requested;
        if(factory_reset_pending)continue;
        if (save_requested && groove_save_ready) {
            qa_running = 0;
            panel_set_layers(0);
            vocal_beat_on=false;
            vocal_send(SAY_STOP,0);
            creative_action(CREATIVE_LIVE);
        }
#else
        groove_buttons(b);
        if (b & (1u << BTN_OCT_DOWN) && oct > -2) { set.oct = (uint8_t)(oct - 1); dirty = 1; t_change = fm1_ms; }
        if (b & (1u << BTN_OCT_UP) && oct < 2) { set.oct = (uint8_t)(oct + 1); dirty = 1; t_change = fm1_ms; }
        if ((e = fm1_enc_take(ENC_PRESETS)) != 0) {   /* detents turned since the last call */
            int32_t c = (int32_t)set.ch + e;
            set.ch = (uint8_t)(c < 0 ? 0 : c > 16 ? 16 : c);
            dirty = 1;
            t_change = fm1_ms;
        }

 #endif

#if !defined(DINGHY_HOST) && !BOARD_SMK37
        if(page!=PAGE_MIDI)learn_armed=false;
        for(unsigned i=0;i<MON_PORTS;i++)monitor_poll(i,fm1_ms);
#endif
        midi_in();
#if !defined(DINGHY_HOST) && !BOARD_SMK37
        deck_link_service();
        save_probe_poll(save_requested);
        groove_autosave();
        stage_enabled=page==PAGE_STAGE;
        const bool viewing=page==PAGE_LAB && lab_tab==LAB_SCOPE;
        if(!viewing)scope.count=0;
        scope_active=viewing;
        if(page!=PAGE_SEQ){draft.ready=draft.preview=false;held_seq_step=16;}
        router_meter_active=page==PAGE_ADVANCED && advanced_detail && advanced_row==ADV_VISUAL;
        panel_meter_active = router_meter_active || (page==PAGE_LAB && lab_tab==LAB_LIVE) || page==PAGE_HOME || page==PAGE_FX || page==PAGE_MIX || page==PAGE_STAGE;
        if (qa_source && qa_running && qa_clock_seen && fm1_ms - qa_last_clock > 500u) {
            qa_running = groove_enabled = 0;
            panel_show();
        }
#endif
        if (clk_bpm && fm1_ms - clk_t0 > 2000u) clk_bpm = 0, clk_run = 0;   /* the clock has stopped coming */

        oct = (int8_t)set.oct;
        base = (uint32_t)((int32_t)KEY0 + 12 * oct);
#ifdef MDMA_PANEL_LCD
        if (voice.gate && !voice.source)
            for (k = 0; k < 27u; ++k)
                if (held[k] == voice.note) lit |= 1u << k;
#else
        if (voice.gate && voice.note >= base && voice.note < base + 27u)
            lit = 1u << (voice.note - base);
#endif
        for (k = 0; k < 27u; k++)
            fm1_led_key(KEY_LED(k), lit >> k & 1u);
#ifdef MDMA_PANEL_LCD
        fm1_led_key(BTN_OCT_DOWN, fm1_in.buttons & (1u<<BTN_OCT_DOWN));
        fm1_led_key(BTN_OCT_UP, fm1_in.buttons & (1u<<BTN_OCT_UP));
        fm1_led_key(BTN_PLAY, (groove_enabled&(GROOVE_DRUMS|GROOVE_BASS))!=0);
        fm1_led_key(BTN_HOME, mix_page());
        fm1_led_key(BTN_FX, fx_held || (mix_page() && (knob_bank==BANK_FX || knob_bank==BANK_EQ || knob_bank==BANK_COLOR)) ||
                    (page==PAGE_ADVANCED && advanced_detail && (advanced_row==ADV_FX || advanced_row==ADV_EQ)));
        fm1_led_key(BTN_SEQ, page == PAGE_SEQ || page==PAGE_VOCAL_SEQ || (sample_editor() && sample_bank==SAMPLE_STEPS) || fill_active || fill_queued);
        fm1_led_key(BTN_EDIT, page == PAGE_EDIT || sound_bank());
        fm1_led_key(BTN_REC,take_active || creative_state()==CREATIVE_CAPTURE);
        fm1_led_key(BTN_LFO,(page==PAGE_LAB && lab_tab==LAB_MATRIX) || (mix_page() && knob_bank==BANK_LFO));
        fm1_led_key(BTN_ENV,(page==PAGE_LAB && lab_tab==LAB_ENV) || (mix_page() && knob_bank==BANK_ENV));
        fm1_led_key(BTN_ARP,page==PAGE_PERF);
        fm1_led_key(BTN_SEL, page==PAGE_SCL || (page==PAGE_STAGE && map_static) || (page==PAGE_MIDI && learn_armed));
        fm1_led_key(BTN_GLO, page==PAGE_GLO || page==PAGE_ADVANCED || page==PAGE_MIDI ||
                    (page==PAGE_LAB && lab_tab==LAB_SYSTEM) || help_visible);
        fm1_led_key(BTN_SAVE, page == PAGE_SAVE);
        if((sample_editor() && sample_bank==SAMPLE_STEPS) || page==PAGE_VOCAL_SEQ){
            unsigned mask=page==PAGE_VOCAL_SEQ?(vocal_mode==VOCAL_BEAT?vocal_steps:0):sample_mask();
            for(unsigned j=0;j<16;j++)fm1_led_key(KEY_LED(sample_keys[j]),(mask>>j)&1);
        }
        static const uint8_t scene_keys[] = {1,3,5,8};
        static const uint8_t layer_keys[] = {10,13,15,17,20,22};
        const bool drum_page=(page==PAGE_SEQ && !seq_layer) || (page==PAGE_LAB && lab_tab==LAB_GROUPS);
        fm1_led_key(KEY_LED(25), panel_all_layers_on());
        fm1_led_key(KEY_LED(scene_keys[panel_scene()]),1);
        for (unsigned i = 0; i < LAYER_COUNT; ++i)
            fm1_led_key(KEY_LED(layer_keys[i]), drum_page?!drum_muted(i):(qa_ready_mask >> layer_order[i]) & 1u);
#else
        fm1_led_key(BTN_OCT_DOWN, oct < 0);
        fm1_led_key(BTN_OCT_UP, oct > 0);
        fm1_led_key(BTN_HOME, groove_enabled != 0);
        fm1_led_key(BTN_FX, (groove_enabled & GROOVE_DRUMS) != 0);
        fm1_led_key(BTN_SEQ, (groove_enabled & GROOVE_BASS) != 0);
        fm1_led_key(BTN_EDIT, (groove_enabled & GROOVE_PLUCK) != 0);
        fm1_led_key(BTN_LFO, (groove_enabled & GROOVE_LEAD) != 0);
        fm1_led_key(BTN_ENV, (groove_enabled & GROOVE_AMB) != 0);
        fm1_led_key(BTN_ARP, 0);
        fm1_led_key(BTN_PLAY, (groove_enabled & 3u) || clk_run || (clk_bpm && fm1_ms - clk_beat_ms < 80u));   /* lit: running; a blink a beat */
#endif
#if BOARD_SMK37
        for (k = 0; k < 16u; k++) {             /* a pad glows lilac while its key sounds */
            uint32_t w = k < 8u ? k + 8u : k - 8u, on = lit >> WHITE[w] & 1u;
            padled_set(k, on ? 90 : 4, on ? 60 : 2, on ? 128 : 8);
        }
        padled_flush();                         /* (sends only what changed) */
#endif

        idle_ok = 1;                            /* the drawing below may read MIDI meanwhile (LCD_IDLE) */
#ifdef MDMA_PANEL_LCD
        access_poll(usb.config!=0);
        const unsigned lcd_at=fm1_ticks();
        touched=touched || keys || b || rel || voice.gate || key_pending;
        bool cancel=touched || groove_enabled || qa_running || qa_save_pending ||
                    page!=PAGE_HOME || groove_sounding;
        if(cancel && (vocal_command&3)==SAY_BOOT)vocal_send(SAY_STOP,0);
        if(splash)splash=!cancel && boot_display(fm1_ms-splash_at);
        bool busy=touched || safe_boot || panel_modal() || page==PAGE_SAVE ||
                  vocal_typing || learn_armed || take_active || help_visible ||
                  reader.active || mirror.active || access_private() || mdma_bt_pairing() ||
                  creative_state()==CREATIVE_CAPTURE || mdma_store_pending(&groove_store);
        if(!splash && !saver_poll(fm1_ms,busy))panel_render();
        const unsigned duration=(fm1_ticks()-lcd_at)/FM1_TICKS_PER_US;
        if(duration>lcd_peak_us)lcd_peak_us=duration;
#else
        if (lit != lit_drawn) { lit_drawn = lit; draw_keys(lit); }
        if (last_note != note_drawn) { note_drawn = last_note; draw_note(); }
        if ((st = (uint32_t)(oct + 2) | (uint32_t)set.ch << 4) != status_drawn) { status_drawn = st; draw_status(oct, set.ch); }
        if ((st = midi_src | clk_bpm << 2 | clk_run << 12) != midi_drawn) { midi_drawn = st; draw_midi(midi_src, clk_bpm, clk_run); }
#ifndef DINGHY_HOST
        if (fm1_ms - perf_checked_ms >= 500u) {
            const uint32_t ticks = mdma_audio_max_ticks;
            perf_checked_ms = fm1_ms;
            if (ticks != perf_drawn) { perf_drawn = ticks; draw_audio_peak(ticks); }
        }
#endif
#endif
        idle_ok = 0;

        if (dirty && quiet() && fm1_ms - t_change > 2000u) {   /* 2 s after the change, when silent (an erase stalls the sound) */
            /* Probe: native SAVE flash writes are deferred. */
            dirty = 0;
        }
#ifdef MDMA_PANEL_LCD
        /* Keys are scanned every 100 us in the timer ISR. Poll the panel
         * once per millisecond, with interrupts enabled, and never add a
         * delay after a long redraw. TIMER4 is also the emulator idle clock. */
        while ((uint32_t)(fm1_ticks()-poll_started)<1000u*FM1_TICKS_PER_US) {}
#endif
    }
}
