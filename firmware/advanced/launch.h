/* SPDX-License-Identifier: GPL-3.0-only */
/* Called from Dinghy before enabling interrupts or touching the selected
 * application's BSS. Only XIP constants, the boot stack and registers exist. */
#include "fm1_cpu1_stop.h"
#include "fm1_mode.h"
#include "mdma_modes.h"
#include "boot_lzma.h"
#include "mdma_images.h"

static int mdma_expand(uint8_t *dst, uint32_t size, const uint8_t *src,
                       uint32_t bytes, uint32_t expected, uint16_t *work)
{
    if (!boot_lzma(dst, size, src, bytes, work)) return 0;
    uint32_t crc = ~0u;
    for (uint32_t i = 0; i < size; ++i) {
        crc ^= dst[i];
        for (unsigned bit = 0; bit < 8u; ++bit)
            crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
    }
    return ~crc == expected;
}

static void mdma_dispatch(void)
{
    /* A warm reset can leave the decoder running. Stop it before reusing
     * SRAM, including when returning to the normal instrument. */
    fm1_cpu1_stop();
    unsigned page = mode_consume();
    if (page == ADV_COUNT) return;
    fm1_wdt_arm(0x0D);
    uint8_t *dst = (uint8_t *)0x01C00000u;
    uint16_t *work = (uint16_t *)0x01C70000u;
    _Static_assert(BOOT_LZMA_PROBS * 2u <= 0x4000u, "decoder overlaps boot stack");
    const int wifi = page == ADV_WIFI;
    int ok = wifi ? mdma_expand(dst, wifi_image_SIZE, wifi_image, sizeof wifi_image, wifi_image_CRC, work)
                  : mdma_expand(dst, router_image_SIZE, router_image, sizeof router_image, router_image_CRC, work);
    if (!ok) fm1_reboot(); /* request already consumed */
    fm1_mode_sync();
    ((void (*)(void))(wifi ? wifi_image_ENTRY : router_image_ENTRY))();
    fm1_reboot();
}

static void mdma_launch(unsigned page)
{
    fm1_audio_stop();
    usb_detach();
    fm1_delay_ms(30);
    bootguard_clear(&bootguard);
    mode_request(page);
    fm1_mode_sync();
    fm1_reboot();
}

static int mdma_unpack_melody(void);
