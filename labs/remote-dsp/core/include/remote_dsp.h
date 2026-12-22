/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef REMOTE_DSP_H
#define REMOTE_DSP_H

#include <stdint.h>

#define RDSP_CONFIG_VERSION 1u
#define RDSP_GAIN_UNITY 65536
#define RDSP_MAX_FRAMES 1024u

typedef enum { RDSP_OK = 0, RDSP_INVALID = -1 } RdspStatus;
typedef enum { RDSP_TRIM = 1, RDSP_BYPASS = 2 } RdspParamId;

typedef struct { uint32_t fs, max_frames, config_version; } RemoteConfig;
typedef struct { uint32_t id; int32_t value_q16; } RemoteParam;

/* Typed, caller-owned storage; fields private to this implementation.
 * Do not persist, inspect from another thread, or expose this layout as ABI. */
typedef struct {
    uint32_t initialized, max_frames, ramp_frames, remaining;
    int32_t trim, current, target, step, direction, remainder, error;
    uint32_t bypass;
} RemoteDSP;

/* Init/reset only when render is stopped or by the render owner.
 * Submissions and process must be serialized by that same owner.
 * External UI/MIDI producers queue to the adapter, not to this instance.
 * For this revision the adapter applies queued commands at block boundaries. */
RdspStatus rdsp_init(RemoteDSP *ctx, const RemoteConfig *cfg);
RdspStatus rdsp_submit(RemoteDSP *ctx, const RemoteParam *param);

/* Signed, interleaved PCM16 stereo, at most cfg->max_frames.
 * Identical pointers or disjoint buffers only. Partial overlap unsupported.
 * Zero frames is a no-op; invalid arguments leave buffers and state unchanged. */
RdspStatus rdsp_process_stereo(RemoteDSP *ctx, const int16_t *in,
                               int16_t *out, uint32_t frames);

/* Gain/bypass does not delay audio. Does not include USB or DAW buffers. */
uint32_t rdsp_latency_frames(void);
#endif
