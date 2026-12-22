/* SPDX-License-Identifier: GPL-3.0-only */
#include "remote_dsp.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%d: %s\n", __LINE__, #x); return 1; } } while (0)

static int verify_rate(uint32_t rate)
{
    RemoteDSP a, b;
    const RemoteConfig config = {rate, RDSP_MAX_FRAMES, RDSP_CONFIG_VERSION};
    CHECK(rdsp_init(&a, &config) == RDSP_OK);
    CHECK(rdsp_init(&b, &config) == RDSP_OK);
    const int16_t identity[] = {0, -1, INT16_MAX, INT16_MIN, 1, 1000, -32767, 32767};
    int16_t sample[sizeof identity / sizeof *identity];
    CHECK(rdsp_process_stereo(&a, identity, sample, 4) == RDSP_OK);
    CHECK(!memcmp(identity, sample, sizeof identity));
    CHECK(rdsp_latency_frames() == 0); /* Core only; not USB round trip. */
    const RemoteParam trim = {RDSP_TRIM, 2 * RDSP_GAIN_UNITY};
    const RemoteParam engage = {RDSP_BYPASS, 0};
    CHECK(rdsp_submit(&a, &trim) == RDSP_OK && rdsp_submit(&b, &trim) == RDSP_OK);
    CHECK(rdsp_process_stereo(&a, identity, sample, 4) == RDSP_OK);
    CHECK(!memcmp(identity, sample, sizeof identity)); /* trim while bypassed */
    CHECK(rdsp_submit(&a, &engage) == RDSP_OK && rdsp_submit(&b, &engage) == RDSP_OK);
    const uint32_t frames = rate / 100;
    int16_t constant[960], contiguous[960], chunks[960];
    for (uint32_t i = 0; i < frames; ++i) {
        constant[2 * i] = 10000;
        constant[2 * i + 1] = -4000;
    }
    memcpy(chunks, constant, frames * 4);
    CHECK(rdsp_process_stereo(&a, constant, contiguous, frames) == RDSP_OK);
    CHECK(rdsp_process_stereo(&b, chunks, chunks, 37) == RDSP_OK);
    CHECK(rdsp_submit(&b, &engage) == RDSP_OK); /* retry must not reset the ramp */
    CHECK(rdsp_process_stereo(&b, chunks + 74, chunks + 74, frames - 37) == RDSP_OK);
    CHECK(!memcmp(contiguous, chunks, frames * 4));
    for (uint32_t i = 1; i < frames; ++i) {
        CHECK(contiguous[2*i] >= contiguous[2*i-2]);
        CHECK(contiguous[2*i+1] <= contiguous[2*i-1]);
    }
    CHECK(contiguous[0] > 10000 && contiguous[0] < 10200);
    CHECK(contiguous[2*frames-2] == 20000 && contiguous[2*frames-1] == -8000);
    CHECK(rdsp_process_stereo(&a, identity, sample, 4) == RDSP_OK);
    CHECK(sample[2] == INT16_MAX && sample[3] == INT16_MIN);
    CHECK(sample[4] == 2 && sample[5] == 2000);
    int16_t previous[sizeof sample / sizeof *sample];
    memcpy(previous, sample, sizeof sample);
    CHECK(rdsp_process_stereo(&a, identity, sample, RDSP_MAX_FRAMES + 1) == RDSP_INVALID);
    CHECK(!memcmp(previous, sample, sizeof sample));
    CHECK(rdsp_process_stereo(&a, NULL, NULL, 0) == RDSP_OK);
    return 0;
}

int main(void)
{
    RemoteDSP ctx = {0};
    const RemoteConfig bad = {96000, RDSP_MAX_FRAMES, RDSP_CONFIG_VERSION};
    CHECK(rdsp_init(&ctx, &bad) == RDSP_INVALID && !ctx.initialized);
    CHECK(verify_rate(44100) == 0 && verify_rate(48000) == 0);
    puts("Remote DSP host: bypass exact, contiguous/in-place ramp, channel isolation, clipping and rejection");
    return EXIT_SUCCESS;
}
