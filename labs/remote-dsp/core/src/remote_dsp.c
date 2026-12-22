/* SPDX-License-Identifier: GPL-3.0-only */
#include "remote_dsp.h"
#include <stddef.h>

enum { UNITY_Q14 = 16384 };

RdspStatus rdsp_init(RemoteDSP *ctx, const RemoteConfig *cfg)
{
    if (!ctx || !cfg || cfg->config_version != RDSP_CONFIG_VERSION ||
        (cfg->fs != 44100u && cfg->fs != 48000u) ||
        !cfg->max_frames || cfg->max_frames > RDSP_MAX_FRAMES)
        return RDSP_INVALID;
    *ctx = (RemoteDSP){0};
    ctx->initialized = 1u;
    ctx->max_frames = cfg->max_frames;
    ctx->ramp_frames = cfg->fs / 100u;
    ctx->bypass = 1u;
    ctx->trim = ctx->current = ctx->target = UNITY_Q14;
    return RDSP_OK;
}

static void retarget(RemoteDSP *ctx, int32_t target)
{
    if (target == ctx->target)
        return; /* Repeated control messages cannot postpone completion. */
    ctx->target = target;
    const int32_t delta = target - ctx->current;
    const int32_t magnitude = delta < 0 ? -delta : delta;
    ctx->direction = delta < 0 ? -1 : 1;
    ctx->remaining = delta ? ctx->ramp_frames : 0u;
    ctx->step = magnitude / (int32_t)ctx->ramp_frames;
    ctx->remainder = magnitude % (int32_t)ctx->ramp_frames;
    ctx->error = 0;
}

RdspStatus rdsp_submit(RemoteDSP *ctx, const RemoteParam *param)
{
    if (!ctx || !ctx->initialized || !param) return RDSP_INVALID;
    if (param->id == RDSP_TRIM) {
        if (param->value_q16 < 0 || param->value_q16 > 2 * RDSP_GAIN_UNITY)
            return RDSP_INVALID;
        ctx->trim = (param->value_q16 + 2) / 4;
    } else if (param->id == RDSP_BYPASS) {
        if (param->value_q16 != 0 && param->value_q16 != RDSP_GAIN_UNITY)
            return RDSP_INVALID;
        ctx->bypass = param->value_q16 != 0 ? 1u : 0u;
    } else {
        return RDSP_INVALID;
    }
    retarget(ctx, ctx->bypass ? UNITY_Q14 : ctx->trim);
    return RDSP_OK;
}

static int16_t apply_gain(int16_t sample, int32_t gain)
{
    /* Product magnitude is <= 2^30, including -32768 at 2x. */
    const int32_t product = (int32_t)sample * gain;
    const int32_t magnitude = product < 0 ? -product : product;
    const int32_t scaled = (magnitude + UNITY_Q14 / 2) / UNITY_Q14;
    const int32_t result = product < 0 ? -scaled : scaled;
    if (result > INT16_MAX) return INT16_MAX;
    if (result < INT16_MIN) return INT16_MIN;
    return (int16_t)result;
}

RdspStatus rdsp_process_stereo(RemoteDSP *ctx, const int16_t *in,
                               int16_t *out, uint32_t frames)
{
    if (!ctx || !ctx->initialized || frames > ctx->max_frames ||
        (frames != 0u && (!in || !out))) return RDSP_INVALID;
    for (uint32_t f = 0; f < frames; ++f) {
        if (ctx->remaining) {
            ctx->current += ctx->direction * ctx->step;
            ctx->error += ctx->remainder;
            if (ctx->error >= (int32_t)ctx->ramp_frames) {
                ctx->current += ctx->direction;
                ctx->error -= (int32_t)ctx->ramp_frames;
            }
            --ctx->remaining;
        }
        const uint32_t i = f * 2u;
        const int16_t left = in[i], right = in[i + 1u];
        out[i] = ctx->current == UNITY_Q14 ? left : apply_gain(left, ctx->current);
        out[i + 1u] = ctx->current == UNITY_Q14 ? right : apply_gain(right, ctx->current);
    }
    return RDSP_OK;
}

uint32_t rdsp_latency_frames(void) { return 0u; }
