/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>

static volatile unsigned mdma_usb_level; /* host playback %, muted until requested */

#if defined(MDMA_TARGET) && FELUCCA_UAC
/* EP4 OUT runs on the same timer as the class-compliant capture and MIDI
 * endpoints. DMA gets a full-speed packet's worth of storage, including
 * padding, even though only 44 or 45 stereo frames are expected per ms. */
static uint32_t mdma_usb_dma[257] __attribute__((aligned(32)));
static uint32_t mdma_usb_ring[1024];
static volatile uint32_t mdma_usb_write, mdma_usb_read, mdma_usb_epoch;
static volatile uint8_t mdma_usb_alt, mdma_usb_gap;

static void mdma_usb_stream(unsigned alt)
{
    mdma_usb_alt = alt;
    ++mdma_usb_epoch;
    if (usb.config) {
        fm1_usb_set_ep4_rx(mdma_usb_dma);
        sie_wr(S_INDEX, 4);
        sie_wr(S_RXMAXP, 0xff); /* Match the FM-1 endpoint initialization. */
        sie_wr(S_RXCSR1, 0x90);
        sie_wr(S_RXCSR2, 0x40);
    }
}

static void mdma_usb_receive(void)
{
    if (!mdma_usb_alt || !usb.config || !usb.up) return;
    sie_wr(S_INDEX, 4);
    uint32_t csr = sie_rd(S_RXCSR1) | (sie_rd(S_RXCSR2) << 8);
    if (!(csr & 1u)) return;
    uint32_t bytes = sie_rd(S_RXCOUNT1) | (sie_rd(S_RXCOUNT2) << 8);
    fm1_usb_rx_sync();
    uint32_t w = mdma_usb_write;
    if (!(bytes & 3u) && bytes <= 184 && w - mdma_usb_read <= 1024 - bytes / 4) {
        for (unsigned i = 0; i < bytes / 4; ++i)
            mdma_usb_ring[(w + i) & 1023] = mdma_usb_dma[i];
        RING_PUBLISH();
        mdma_usb_write = w + bytes / 4;
    } else {
        /* Discarded PCM breaks a take even if the FIFO never runs dry. */
        mdma_usb_gap = 1;
    }
    csr = (csr & ~0x164u) | 0x10u;
    sie_wr(S_RXCSR1, csr & 255);
    sie_wr(S_RXCSR2, csr >> 8);
}

/* The sampler shares the monitor's read head. Only publish snapshots during
 * USB capture. Startup buffering generates no frames, loss cancels the take. */
extern int mdma_usb_taking(void);
extern void mdma_usb_input_frame(uint32_t epoch, unsigned valid, int16_t l, int16_t r);

/* Run after the host send to avoid feeding a DAW back into itself. The
 * sampler sees stereo before monitor gain. A fractional read head tracks
 * the difference between the USB host clock and the FM-1's I2S crystal. */
static void mdma_usb_mix(int32_t *out, uint32_t n, int32_t master)
{
    static uint32_t epoch, phase, running;
    uint32_t id = mdma_usb_epoch, w = mdma_usb_write, r = mdma_usb_read;
    unsigned level = mdma_usb_level;
    int taking = mdma_usb_taking();
    if (mdma_usb_gap) {
        mdma_usb_gap = 0;
        if (taking) {
            mdma_usb_input_frame(id, 0, 0, 0);
            taking = 0;
        }
    }
    if ((!level && !taking) || id != epoch || !mdma_usb_alt ||
        !usb.config || !usb.up || usb.suspended) {
        if (taking) mdma_usb_input_frame(id, 0, 0, 0);
        epoch = id;
        phase = running = 0;
        mdma_usb_read = w;
        return;
    }
    uint32_t fill = w - r;
    if (!running && fill < 512) return;
    if (fill < n + 4) {
        if (taking) mdma_usb_input_frame(id, 0, 0, 0);
        phase = running = 0;
        mdma_usb_read = w;
        return;
    }
    running = 1;
    int32_t step = 65510 + (int32_t)fill - 512;
    int32_t gain = master * (int32_t)(level > 100 ? 100 : level) / 100;
    RING_PUBLISH();
    for (unsigned i = 0; i < n; ++i) {
        uint32_t a = mdma_usb_ring[(r + (phase >> 16)) & 1023];
        uint32_t b = mdma_usb_ring[(r + (phase >> 16) + 1) & 1023];
        int32_t f = (phase >> 4) & 4095;
        int16_t pcm[2];
        for (unsigned ch = 0; ch < 2; ++ch) {
            int32_t x = (int16_t)(a >> (16 * ch)), y = (int16_t)(b >> (16 * ch));
            pcm[ch] = x + (((y - x) * f) >> 12);
            if (!level) continue;
            int32_t v = *out + ((pcm[ch] * gain) >> 12);
            *out++ = v < -32767 ? -32767 : v > 32767 ? 32767 : v;
        }
        if (taking) mdma_usb_input_frame(id, 1, pcm[0], pcm[1]);
        phase += step;
    }
    RING_PUBLISH();
    mdma_usb_read = r + (phase >> 16);
    phase &= 65535;
}

static const char *mdma_usb_status(void)
{
    if (!usb.config || usb.suspended) return "OFFLINE";
    if (!uac.flowing) return mdma_usb_alt ? "PLAY" : "READY";
    if (mdma_usb_alt) return uac.r48 ? "DUPLEX 48" : "DUPLEX 44.1";
    return uac.r48 ? "REC 48" : "REC 44.1";
}
#else
static const char *mdma_usb_status(void) { return "OFFLINE"; }
#endif
