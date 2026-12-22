/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include <stdint.h>

/* Session state, separate from the six saved synth strips. The foreground
 * edits individual bytes and aligned masks. The ISR latches one hit at a time. */
enum { SAMPLE_FREE, SAMPLE_DERIVE, SAMPLE_USER };
enum { SAMPLE_PUNCH, SAMPLE_LOOP, SAMPLE_BEAT, SAMPLE_PLAYBACK_COUNT };
typedef struct {
    uint16_t hits,derived;
    uint8_t mode,variation,slice[16],pitch[16],level[16],playhead,solo;
} SamplePattern;
#define SAMPLE_DEFAULTS { .pitch={12,12,12,12,12,12,12,12,12,12,12,12,12,12,12,12}, \
    .level={127,127,127,127,127,127,127,127,127,127,127,127,127,127,127,127}, .playhead=16 }
#define SESSION_LFO_SLOTS 4
#define SESSION_MOD_BYTES (4+4*SESSION_LFO_SLOTS)
#define SESSION_MOD_DEFAULTS {0,0,127,0,32,0,0,0,32,0,0,0,32,0,0,0,32,0,0,0}
#ifdef MDMA_CREATIVE_IMPLEMENTATION
volatile SamplePattern sample_pattern=SAMPLE_DEFAULTS;
volatile uint8_t mdma_session_muted;
volatile uint8_t session_mod[2][SESSION_MOD_BYTES]={SESSION_MOD_DEFAULTS,SESSION_MOD_DEFAULTS};
volatile uint8_t sample_playback=SAMPLE_LOOP,sample_beat_mode=SAMPLE_DERIVE;
#elif MDMA_NETWORK
extern volatile SamplePattern sample_pattern;
extern volatile uint8_t mdma_session_muted;
extern volatile uint8_t session_mod[2][SESSION_MOD_BYTES];
extern volatile uint8_t sample_playback,sample_beat_mode;
#else
static volatile SamplePattern sample_pattern=SAMPLE_DEFAULTS;
static volatile uint8_t mdma_session_muted;
static volatile uint8_t session_mod[2][SESSION_MOD_BYTES]={SESSION_MOD_DEFAULTS,SESSION_MOD_DEFAULTS};
static volatile uint8_t sample_playback=SAMPLE_LOOP,sample_beat_mode=SAMPLE_DERIVE;
#endif
void creative_transport(int running);
void creative_step(unsigned frame,unsigned step,unsigned city,unsigned scene,uint16_t kick,uint16_t accents);

/* Independent ramps for the two session strips. A mute changes only their
 * post-insert contribution, not the source, take, note or reader. */
static inline unsigned session_mute_step(unsigned gain,unsigned target)
{
    return gain<target?gain+1:gain>target?gain-1:gain;
}

/* Pre-insert amplitude modulation. Update at 44100/32 Hz, interpolate the
 * Q15 gain every frame. Variable divisions occur only on gate edges. The neutral
 * path bypasses arithmetic entirely, preserving the original PCM. */
typedef struct {
    unsigned env,attack,decay,release,phase[SESSION_LFO_SLOTS],tick;
    int gain,delta;
} SessionEnvelope;

static inline unsigned session_time(unsigned knob)
{
    return knob*8u;
}

static inline int session_enabled(const volatile uint8_t *p)
{
    return p[0] || p[2]!=127 || p[3] || p[5] || p[9] || p[13] || p[17];
}

static inline void session_trigger(SessionEnvelope *e,const volatile uint8_t *p)
{
    const unsigned a=session_time(p[0]),d=session_time(p[1]);
    e->env=a?0:32768;
    e->gain=(int)e->env*32;
    e->attack=a?(32768+a-1)/a:0;
    /* Keep a full-scale decay rate available when SUSTAIN is lowered
     * live after a neutral note-on. */
    unsigned drop=p[2]==127?32768:32768-p[2]*256;
    e->decay=d?(drop+d-1)/d:32768;
    for(unsigned i=0;i<SESSION_LFO_SLOTS;i++)e->phase[i]=0;
    e->release=e->tick=0;
}

/* Discard a partial ramp or LFO when the strip returns to unity. On
 * re-entry, a held note starts from the audible gain, not a stale ramp. */
static inline void session_bypass(SessionEnvelope *e,const volatile uint8_t *p)
{
    if(e->attack || e->release || e->phase[0] || e->phase[1] || e->phase[2] || e->phase[3] || e->tick || e->env!=32768 || e->gain!=32768*32)
        session_trigger(e,p);
}

static inline void session_release(SessionEnvelope *e,unsigned ticks)
{
    if(ticks && !e->release){
        e->release=e->env?(e->env+ticks-1)/ticks:1;
        e->tick=0;
    }
}

static inline int session_gain(SessionEnvelope *e,const volatile uint8_t *p)
{
    if(!e->tick){
        e->tick=32;
        if(e->release)e->env=e->env>e->release?e->env-e->release:0;
        else if(e->attack){
            e->env+=e->attack;
            if(e->env>=32768){e->env=32768;e->attack=0;}
        }else{
            unsigned sustain=p[2];
            sustain=(sustain+(sustain==127))*256;
            e->env=e->env>sustain+e->decay?e->env-e->decay:sustain;
        }
        unsigned target=e->env;
        for(unsigned slot=0;slot<SESSION_LFO_SLOTS;slot++){
            const volatile uint8_t *lfo=p+4+slot*4;
            unsigned depth=lfo[1];
            if(slot && !depth)continue;
            unsigned phase=(e->phase[slot]+(lfo[3]<<9))&65535u;
            unsigned triangle=phase<32768?phase:65536-phase;
            unsigned square=triangle>=16384?32768:0;
            unsigned shape=lfo[2];
            shape+=shape==127;depth+=depth==127;
            unsigned wave=(triangle*(128-shape)+square*shape)>>7;
            target=(target*(32768-((wave*depth)>>7)))>>15;
            e->phase[slot]=(e->phase[slot]+5+lfo[0]*37u/10u)&65535u;
        }
        e->gain&=~31;
        e->delta=(int)target-(e->gain>>5);
    }
    --e->tick;
    e->gain+=e->delta;
    return e->gain>>5;
}
