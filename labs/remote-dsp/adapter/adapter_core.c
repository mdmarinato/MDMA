/* SPDX-License-Identifier: GPL-3.0-only */
#include "remote_dsp.h"
#include <stdlib.h>

#if defined(_WIN32)
#  define BRIDGE_EXPORT __declspec(dllexport)
#else
#  define BRIDGE_EXPORT __attribute__((visibility("default")))
#endif

/* Python does not know the internal size or layout of RemoteDSP. */
BRIDGE_EXPORT void *rdsp_bridge_open(void)
{
    RemoteDSP *ctx = calloc(1, sizeof *ctx);
    if (!ctx) return NULL;
    const RemoteConfig cfg = {44100, 256, RDSP_CONFIG_VERSION};
    const RemoteParam trim = {RDSP_TRIM, RDSP_GAIN_UNITY / 4};
    const RemoteParam active = {RDSP_BYPASS, 0};
    if (rdsp_init(ctx, &cfg) != RDSP_OK ||
        rdsp_submit(ctx, &trim) != RDSP_OK ||
        rdsp_submit(ctx, &active) != RDSP_OK) {
        free(ctx);
        return NULL;
    }
    return ctx;
}
BRIDGE_EXPORT int rdsp_bridge_process(void *ctx, const int16_t *in,
                                    int16_t *out, uint32_t frames)
{
    return rdsp_process_stereo(ctx, in, out, frames);
}
/* A relative detent is an AUX level change, never a new routing command.
 * The renderer owns this context and applies trim at a block boundary. */
BRIDGE_EXPORT int rdsp_bridge_trim(void *ctx, uint32_t steps)
{
    if (steps > 16u) return RDSP_INVALID;
    const RemoteParam trim = {RDSP_TRIM, (int32_t)steps * (RDSP_GAIN_UNITY / 64)};
    return rdsp_submit(ctx, &trim);
}

BRIDGE_EXPORT void rdsp_bridge_close(void *ctx)
{
    free(ctx);
}
