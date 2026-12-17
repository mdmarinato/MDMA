/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MDMA_STUDIO_H
#define MDMA_STUDIO_H
/* Order is the stable MGR7 wire layout and the Studio knob grid. Zero
 * retains the legacy sound. Amounts are unsigned 7-bit unless bounded. */
enum {
    DUCK_DEPTH, DUCK_ATTACK, DUCK_RELEASE, DUCK_CURVE,
    DUCK_SOURCE, DUCK_TARGET, VELOCITY, TRANSIENT,
    ENERGY_INTRO, ENERGY_GROOVE, ENERGY_TENSION, ENERGY_PEAK,
    HUMAN_TIME, HUMAN_LEVEL, HUMAN_SEED, MORPH_BARS,
    XY_PATH, XY_SPEED, XY_SIZE, XY_SEND,
    HP_CUT, MONO_LOW, AIR, TRIM,
    HAT_SWING, OPEN_SWING, CLAP_SWING, PERC_SWING,
    EU_LANE, EU_PULSES, EU_LENGTH, EU_ROTATE,
    EU_ACCENT, EU_CHANCE, BASS_MODEL, REVERB_MODEL,
    DRUM_BODY, BASS_BITE, PLUCK_EDGE, LEAD_EDGE,
    AMB_WIDTH, SPARK_EDGE, MOD_SYNC, LIMITER,
    XY_X, XY_Y, RECONSTRUCTION, DITHER,
    PHRASE_MODE, PHRASE_DENSITY, PHRASE_ACCENT, PLUCK_REPLY,
    BASS_CYCLE, BASS_GLIDE, BASS_BODY, LEAD_TRIANGLE, STUDIO_COUNT
};
static volatile uint8_t studio[STUDIO_COUNT];
static const uint8_t studio_limit[STUDIO_COUNT]={
    127,127,127,127, 6,3,127,127, 127,127,127,127, 127,127,127,16,
    5,8,127,127, 127,127,127,127, 40,40,40,40, 5,16,16,15,
    127,100,2,1, 127,127,127,127, 127,127,8,2, 3,3,1,1, 6,100,127,127, 6,127,127,127
};
static bool project_mode;
static unsigned studio_page;
static volatile unsigned peak_hold;
static uint32_t pattern_hash(uint32_t x)
{
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    return x ^ (x >> 16);
}
#endif
