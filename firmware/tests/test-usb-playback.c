/* SPDX-License-Identifier: GPL-3.0-only */
/* Exercise the device's USB monitor with mocked EP4 registers. */
#include <stdint.h>
#include <assert.h>
#include <string.h>
#define MDMA_TARGET
#define FELUCCA_UAC 1
#define RING_PUBLISH() ((void)0)
enum { S_RXCSR1, S_RXCSR2, S_INDEX, S_RXMAXP, S_RXCOUNT1, S_RXCOUNT2 };
static uint32_t regs[6], FM1_USB_EP4_RADR;
static struct { int config, up, suspended; } usb;
static struct { int flowing, r48; } uac;
static void sie_wr(unsigned r, unsigned v) { regs[r] = v; }
static unsigned sie_rd(unsigned r) { return regs[r]; }
static void fm1_usb_rx_sync(void) {}
static void fm1_usb_set_ep4_rx(void *p) { FM1_USB_EP4_RADR = (uint32_t)(uintptr_t)p; }
#ifdef MDMA_USB_INPUT_LABS
#include "input.h"
#include "input-bank.h"
static InputLoop usb_take;
static Input sources[SOURCES];
static unsigned callbacks;
int usb_test_taking(void) { return usb_take.tap.armed || mdma_usb_taking(); }
#define mdma_usb_taking usb_test_taking
void mdma_usb_input_frame(uint32_t epoch, unsigned valid, int16_t l, int16_t r)
{
    ++callbacks;
    if (capture_pending && !input_started) { input_epoch = epoch; input_started = 1; }
    bank_frame(valid && epoch == input_epoch,l,r);
    sources[USB_IN] = (Input){{{l, r}}, epoch, valid};
    input_record(&usb_take, sources);
}
#else
int mdma_usb_taking(void) { return 0; }
void mdma_usb_input_frame(uint32_t epoch, unsigned valid, int16_t l, int16_t r)
{
    (void)epoch; (void)valid; (void)l; (void)r;
    assert(0 && "idle USB monitor entered sampler");
}
#endif
#include "../src/mdma_usb.h"

static void packet(unsigned bytes)
{
    regs[S_RXCSR1] = 1;
    regs[S_RXCOUNT1] = bytes & 255;
    regs[S_RXCOUNT2] = bytes >> 8;
    mdma_usb_receive();
}
/* T09. Interrupt a running monitor with enough old audio queued for another
 * block. Keep local music audible and require fresh stereo data on return. */
static void interrupt_playback(int suspend)
{
    int32_t bus[512];
    for (int i = 0; i < 512; ++i) bus[i] = 37;
    for (int i = 0; i < 7; ++i) packet(176);
    assert(mdma_usb_write - mdma_usb_read >= 512);
    if (suspend) {
        usb.suspended = 1;
        assert(!strcmp(mdma_usb_status(), "OFFLINE"));
    } else {
        /* Re-enumerate entirely between two audio interrupts. */
        usb.config = usb.up = 0;
        mdma_usb_stream(0);
        uint32_t before = mdma_usb_write;
        packet(176);
        assert(mdma_usb_write == before);
        usb.config = usb.up = 1;
        mdma_usb_stream(1);
    }
    mdma_usb_mix(bus, 256, 4096);
    assert(mdma_usb_read == mdma_usb_write);
    usb.suspended = 0;
    for (int i = 0; i < 46; ++i) mdma_usb_dma[i] = suspend ? 0x1000f000u : 0x2000e000u;
    for (int i = 0; i < 11; ++i) packet(176);
    mdma_usb_mix(bus, 256, 4096);
    for (int i = 0; i < 512; ++i) assert(bus[i] == 37);
    packet(176);
    mdma_usb_mix(bus, 256, 4096);
    int expected = suspend ? 2048 : 4096;
    for (int i = 0; i < 512; i += 2) {
        assert(bus[i] == 37 - expected);
        assert(bus[i + 1] == 37 + expected);
    }
}

#ifdef MDMA_USB_INPUT_LABS
static void feed_bank(int sign)
{
    int32_t bus[512]={0};
    for(unsigned i=0;i<45;i++)
        mdma_usb_dma[i]=(uint32_t)(uint16_t)(8000*sign)<<16 | (uint16_t)(12000*sign);
    if(sign){
        for(unsigned i=0;i<12 && mdma_usb_write-mdma_usb_read<530;i++)packet(180);
        assert(mdma_usb_write-mdma_usb_read>=530);
    }
    usb.suspended=!sign;
    mdma_usb_mix(bus,256,4096);
    usb.suspended=0;
}

static void test_dropped_packet(unsigned bytes)
{
    Take *original = active_take;
    unsigned revision = creative_wave_revision();
    assert(creative_capture_bar(240, 0));
    feed_bank(-1);
    assert(capture_progress == 256);
    if (bytes == 180) {
        while (mdma_usb_write - mdma_usb_read <= 1024 - 45) packet(180);
    }
    uint32_t written = mdma_usb_write;
    packet(bytes);
    assert(mdma_usb_write == written);
    feed_bank(-1);
    assert(!capture_pending && active_take == original);
    assert(creative_wave_revision() == revision);
    feed_bank(1);
    assert(!capture_pending);
}

static void test_usb_take(void)
{
    int32_t bus[512];
    for (unsigned i = 0; i < 512; ++i) bus[i] = 40000;
    mdma_usb_level = 0;
    mdma_usb_stream(1);
    mdma_usb_mix(bus, 256, 4096);
    assert(!callbacks);
    sources[USB_IN] = (Input){.valid = true, .epoch = mdma_usb_epoch};
    assert(input_arm(&usb_take, USB_IN, sources, 256));
    /* 538 frames gives a unit interpolation step. Start with digital silence. */
    for (int packet_no = 0; packet_no < 12; ++packet_no) {
        for (int i = 0; i < 45; ++i) {
            int v = packet_no * 45 + i;
            mdma_usb_dma[i] = (uint32_t)(uint16_t)(-v) << 16 | (uint16_t)v;
        }
        packet(packet_no == 11 ? 172 : 180);
        if (packet_no == 10) {
            mdma_usb_mix(bus, 256, 4096);
            assert(usb_take.tap.armed && !usb_take.written);
        }
    }
    mdma_usb_mix(bus, 256, 0);
    assert(usb_take.length == 256);
    for (int reason = 0; reason < 5; ++reason) {
        if (reason) {
            sources[USB_IN] = (Input){.valid = true, .epoch = mdma_usb_epoch};
            for (int i = 0; i < 12; ++i) packet(180);
        }
        assert(input_arm(&usb_take, USB_IN, sources, 768));
        mdma_usb_mix(bus, 256, 4096);
        assert(usb_take.written == 256);
        if (reason == 0) usb.suspended = 1;
        if (reason == 1) { mdma_usb_stream(0); mdma_usb_stream(1); }
        if (reason == 2) usb.up = 0;
        if (reason == 3) mdma_usb_stream(0);
        /* Last case exhausts the FIFO without losing the USB session. */
        if (reason == 4) mdma_usb_mix(bus, 256, 4096);
        mdma_usb_mix(bus, 256, 4096);
        assert(!usb_take.tap.armed && !sources[USB_IN].valid);
        for (int i = 0; i < 256; ++i) {
            Stereo frame = input_replay(&usb_take);
            assert(frame.ch[0] == i && frame.ch[1] == -i);
        }
        usb.suspended = 0;
        usb.up = 1;
        if (!mdma_usb_alt) mdma_usb_stream(1);
        unsigned before = callbacks;
        for (int i = 0; i < 12; ++i) packet(180);
        mdma_usb_mix(bus, 256, 4096);
        assert(callbacks == before && !usb_take.tap.armed);
        assert(mdma_usb_read == mdma_usb_write);
    }
    for (unsigned i = 0; i < 512; ++i) assert(bus[i] == 40000);
    /* A fresh take can be armed with the monitor and master attenuated. */
    mdma_usb_level = 50;
    sources[USB_IN] = (Input){.valid = true, .epoch = mdma_usb_epoch};
    for (int i = 0; i < 12; ++i) packet(180);
    assert(input_arm(&usb_take, USB_IN, sources, 256));
    memset(bus, 0, sizeof bus);
    mdma_usb_mix(bus, 256, 2048);
    assert(!usb_take.tap.armed);
    for (int i = 0; i < 256; ++i) {
        Stereo frame = input_replay(&usb_take);
        assert(frame.ch[0] >= 495 && frame.ch[0] <= 539);
        assert(bus[2*i] == (frame.ch[0] >> 2));
        assert(bus[2*i+1] == (frame.ch[1] >> 2));
    }
}
#endif

int main(void)
{
    int32_t out[512] = {0};
    assert(!strcmp(mdma_usb_status(), "OFFLINE"));
    usb.config = usb.up = 1;
    mdma_usb_stream(1);
    assert(!strcmp(mdma_usb_status(), "PLAY"));
    uac.flowing = uac.r48 = 1;
    assert(!strcmp(mdma_usb_status(), "DUPLEX 48"));
    for (int i = 0; i < 46; ++i) mdma_usb_dma[i] = 0xc0004000u;
    packet(188);
    packet(1023);
    assert(!mdma_usb_write);
    packet(176);
    mdma_usb_mix(out, 256, 4096);
    assert(mdma_usb_read == 44 && out[0] == 0);
    mdma_usb_level = 50;
    for (int i = 0; i < 12; ++i) packet(176);
    out[510] = 32000;
    out[511] = -32000;
    mdma_usb_mix(out, 256, 4096);
    assert(out[0] == 8192 && out[1] == -8192);
    assert(out[510] == 32767 && out[511] == -32767);
    interrupt_playback(0);
    interrupt_playback(1);
    for (int i = 0; i < 46; ++i) mdma_usb_dma[i] = 0xc0004000u;
    mdma_usb_stream(0);
    mdma_usb_stream(1);
    mdma_usb_mix(out, 256, 4096);
    assert(out[0] == 8192 && mdma_usb_write == mdma_usb_read);
    /* 100 seconds of playback with independent 44.1 and 44.118 kHz clocks. */
    unsigned elapsed = 0;
    for (unsigned i = 0; i < 100000; ++i) {
        packet((44 + (i % 10 == 9)) * 4);
        elapsed += 44118;
        if (elapsed >= 256000) {
            elapsed -= 256000;
            memset(out, 0, sizeof out);
            mdma_usb_mix(out, 256, 2048);
            if (i > 20) assert(out[0] == 4096 && out[511] == -4096);
        }
    }
#ifdef MDMA_USB_INPUT_LABS
    (void)deck_process;
    test_usb_take();
    mdma_usb_stream(0);mdma_usb_stream(1);
    mdma_usb_mix(out,256,4096);
    mdma_usb_level=0;
    creative_input_set(2);
    test_receiver_bank(feed_bank);
    test_dropped_packet(180); /* no room for the complete packet */
    test_dropped_packet(179); /* incomplete stereo frame */
#endif
    return 0;
}
