/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include <stdint.h>

/* Session state, separate from the six saved synth strips. The foreground
 * edits individual bytes and aligned masks. The ISR latches one hit at a time. */
enum { SAMPLE_FREE, SAMPLE_DERIVE, SAMPLE_USER };
typedef struct {
    uint16_t hits,derived;
    uint8_t mode,variation,slice[16],pitch[16],level[16],playhead,solo;
} SamplePattern;
#define SAMPLE_DEFAULTS { .pitch={12,12,12,12,12,12,12,12,12,12,12,12,12,12,12,12}, \
    .level={127,127,127,127,127,127,127,127,127,127,127,127,127,127,127,127}, .playhead=16 }
#ifdef MDMA_CREATIVE_IMPLEMENTATION
volatile SamplePattern sample_pattern=SAMPLE_DEFAULTS;
#elif MDMA_NETWORK
extern volatile SamplePattern sample_pattern;
#else
static volatile SamplePattern sample_pattern=SAMPLE_DEFAULTS;
#endif
void creative_transport(int running);
void creative_step(unsigned frame,unsigned step,unsigned city,unsigned scene,uint16_t kick,uint16_t accents);
