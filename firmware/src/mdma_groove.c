#include <stdbool.h>
#include "mdma_scenes.h"
#ifdef MDMA_PANEL_LCD
#define MDMA_VOCAL_INSERT
static int post_begin(unsigned);
static void post_frame(unsigned,int *,int *);
static int vocal_post_tail(void);
#include "mdma_vocal.h"
#endif
#if defined(MDMA_TARGET) && MDMA_NETWORK
#include "mdma_sample.h"
#endif
/* SPDX-License-Identifier: GPL-3.0-only */
typedef struct {
    uint16_t hit[6];
    int8_t note[16];
    uint16_t accent, slide;
} GroovePattern;
#ifdef MDMA_PACKED_GROOVE_LAB
#include "mdma_groove_packed.h"
#ifndef MDMA_TARGET
/* Host tests retain reference lookup for exact comparison only. */
#include "mdma_groove_patterns.h"
#endif
typedef struct {const uint16_t *hit; const int8_t *note; uint16_t accent,slide;} GrooveView;
static inline GrooveView groove_lookup_view(unsigned bank,unsigned scene,unsigned var)
{
    uint16_t id=groove_packed_patterns[bank][scene][var];
    const GrooveBassRow *b=groove_packed_bass(id);
    return (GrooveView){groove_packed_hits(id),b->note,b->accent,b->slide};
}
#define GROOVE_REF(name,bank,scene,var) GrooveView name##_view=groove_lookup_view(bank,scene,var); const GrooveView *name=&name##_view
#else
#include "mdma_groove_patterns.h"
#define GROOVE_REF(name,bank,scene,var) const GroovePattern *name=&groove_patterns[bank][scene][var]
#endif
enum { DAC_HZ=44100, MIX_DIV=4, MIX_HZ=DAC_HZ/MIX_DIV, TICKS_PER_FRAME=544 };


typedef struct {
    uint8_t bpm, scene, variation, drum, bass, tone, lead;
} GrooveEdit;
enum { FACTORY_COUNT = 3, CITY_COUNT = 8, LAYER_COUNT = 6 };
typedef struct {
    const char *name;
    uint32_t seed;
    uint8_t bpm, tonic, swing;
    uint16_t colour, lead_brightness;
    uint32_t lead_speed;
    int8_t lead_edits[4];
} CityRecipe;
#include "mdma_city_recipes.h"
enum { RECIPE_COUNT = sizeof city_recipes / sizeof city_recipes[0] };
_Static_assert(RECIPE_COUNT < 32, "recipe uniqueness bitmap overflow");
static volatile uint8_t city_count = FACTORY_COUNT;
static uint8_t city_recipe[CITY_COUNT];
static volatile uint8_t city_ghost_grid[CITY_COUNT];
static volatile uint8_t city_bass_alien[CITY_COUNT];

static unsigned city_pattern_bank(unsigned city)
{
    if (city < FACTORY_COUNT) return city;
    return city_recipe[city] ? FACTORY_COUNT + city_recipe[city] - 1u : 0;
}
static const CityRecipe *city_get_recipe(unsigned city)
{
    return city < FACTORY_COUNT || !city_recipe[city] ? 0 : &city_recipes[city_recipe[city] - 1u];
}
static unsigned pattern_origin(uint32_t origins, unsigned layer)
{
    return (origins >> (3u * layer)) & 7u;
}

static const char *const city_label[FACTORY_COUNT] = {"BUZIOS", "RIO", "IBIZA"};
static GrooveEdit groove_edits[CITY_COUNT] = {
    {132,0,0,80,80,50,14}, {132,0,0,80,80,50,14}, {132,0,0,80,80,50,14}
};
static uint8_t layer_variation[CITY_COUNT][LAYER_COUNT];
static void select_scene(unsigned city,unsigned scene)
{
    groove_edits[city].scene=scene;
    if(flow_mode)++flow_restart;
}
static uint8_t layer_origin[CITY_COUNT][LAYER_COUNT] = {
    {0,0,0,0,0,0}, {1,1,1,1,1,1}, {2,2,2,2,2,2}
};
static volatile uint32_t layer_patterns, layer_origins_command, harmonic_controls = 10u << 8;
static volatile uint8_t city_lead_alien[CITY_COUNT];
static volatile uint32_t city_voice_edit[CITY_COUNT][LAYER_COUNT];
static volatile uint32_t city_lead_home[CITY_COUNT], city_lead_borrowed[CITY_COUNT];
static volatile uint32_t city_ghost_time_q12[CITY_COUNT], lead_recall_serial;
static volatile int32_t city_ghost_offset[CITY_COUNT];
static uint8_t city_tonic[CITY_COUNT], city_major[CITY_COUNT];
static volatile uint8_t city_swing[CITY_COUNT] = {10, 14, 12};
/* Global performance controls override the live engine only. Legacy
 * city values stay round-trippable in projects and older firmware. */
#ifdef MDMA_PANEL_LCD
static volatile uint8_t global_swing=10;
static uint8_t global_release;
#define LIVE_SETTING(global,legacy) (global)
#else
#define LIVE_SETTING(global,legacy) (legacy)
#endif
static volatile unsigned queued_city = CITY_COUNT, playing_city;
static volatile uint32_t city_switch_serial;
static volatile bool mix_break;
static volatile uint32_t audio_activity_serial;
static volatile bool fill_queued, fill_active;
static volatile unsigned fill_length=4,live_scene;
static volatile uint8_t scene_mutes[4]; /* bit 6 marks a stored group */
static volatile int8_t cents[12];
static uint32_t tuned_inc(uint32_t inc,unsigned pitch)
{
    const int fine=cents[pitch%12];
    if(!fine)return inc;
    /* Third-order exp2 in Q24 over +/-50 cents, at note onset only. */
    const int x=fine*9691;
    const int square=(int)(((int64_t)x*x)>>24);
    const int factor=x+square/2+(int)(((int64_t)x*square)>>24)/6;
    return inc+(int32_t)(((int64_t)inc*factor)>>24);
}
static uint8_t active_city;
static volatile uint32_t groove_command, groove_enabled, groove_sounding;
static uint32_t groove_rng = 1, groove_remaining, groove_step, groove_bar;
static uint32_t bass_phase,bass_inc,bass_sub_phase,bass_phase2;
static uint32_t bass_gate_frames;
static bool bass_step_rest,lead_step_rest;
static const uint32_t inc_octave[12] = {
        3185015,3374406,3575058,3787642,4012867,4251485,4504291,4772130,5055896,5356535,5675051,6012507
    }; /* C1..B1, Q32 phase at 44.1 kHz */

static void groove_publish(void)
{
    const GrooveEdit *e = &groove_edits[active_city];
    uint32_t patterns = 0, origins = 0;
    for (unsigned layer = 0; layer < LAYER_COUNT; ++layer) {
        patterns |= (uint32_t)layer_variation[active_city][layer] << (3 * layer);
        origins |= (uint32_t)layer_origin[active_city][layer] << (3u * layer);
    }
    layer_patterns = patterns;
    layer_origins_command = origins;
    harmonic_controls = city_tonic[active_city] | (uint32_t)city_major[active_city] << 4 |
                        (uint32_t)city_swing[active_city] << 8;
    groove_command = e->bpm | (uint32_t)e->scene << 8 | (uint32_t)e->variation << 10 |
                     (uint32_t)e->drum << 13 | (uint32_t)e->bass << 20;
}
static volatile uint32_t groove_tone = 50;
static int32_t groove_triangle(uint32_t p)
{
    uint32_t x = p >> 16;
    return (int32_t)(x < 32768u ? x * 2u : (65535u - x) * 2u) - 32768;
}
static uint32_t groove_inc(unsigned semitone)
{
    return tuned_inc(inc_octave[semitone % 12] << (semitone / 12),semitone);
}
static unsigned groove_pitch(unsigned semitone)
{
    static const uint8_t scales[2][8] = {{0,2,3,5,7,8,10,12}, {0,2,4,5,7,9,11,12}};
    const unsigned config = harmonic_controls;
    const uint8_t *scale = scales[(config >> 4) & 1u];
    const unsigned pitch = semitone % 12u;
    unsigned best = 0, distance = 12;
    for (unsigned i = 0; i < 8; ++i) {
        if (scales[0][i] == pitch) {
            best = scale[i];
            break;
        }
        const unsigned delta = pitch > scale[i] ? pitch - scale[i] : scale[i] - pitch;
        if (delta <= distance) { best = scale[i]; distance = delta; }
    }
    return semitone - pitch + best + (config & 15u);
}

#include "mdma_timbres.h"
static unsigned voice_bank[6];
#include "mdma_qa.c"
#ifdef MDMA_PANEL_LCD
#include "mdma_session_fx.h"
static int vocal_post_tail(void)
{
    if(post_state[POST_VOCAL].tail)return 1;
    if(post_peak[POST_VOCAL])post_peak[POST_VOCAL]=post_peak[POST_VOCAL]*15u/16;
    return 0;
}
#endif
#include "mdma_scope.c"
#include "mdma_lead.c"
#include "mdma_voice.c"
#include "mdma_arrangement.c"
#include "mdma_drone.c"
#include "mdma_finish.c"
#include "mdma_melody.c"
#include "mdma_stage.c"
#include "mdma_returns.c"
#include "mdma_acid.c"
#include "mdma_steps.c"
#include "mdma_phrase.c"
#include "mdma_bass_phrase.c"
/* Audio publishes the latest sequenced note. MIDI I/O runs in the panel loop. */
static volatile uint32_t melody_midi_event[5];
static void melody_midi_step(unsigned lane,int value)
{
    if(value==STEP_TIE)return;
    unsigned note=value>0?(unsigned)value:0;
    if(note || (melody_midi_event[lane]&127u))
        melody_midi_event[lane]=((melody_midi_event[lane]+128u)&~127u)|note;
}


#include "mdma_drums.c"
#include "mdma_keys.c"

static unsigned audio_lead_city = CITY_COUNT, audio_lead_origin = CITY_COUNT;
static uint32_t lead_seen_recall;

static void groove_lead_controls(unsigned city, unsigned origin)
{
    static const int32_t factory_brightness[] = {18022,19661,21299};
    const CityRecipe *recipe = city_get_recipe(origin);
    const int32_t brightness = recipe ? recipe->lead_brightness : factory_brightness[origin < FACTORY_COUNT ? origin : 0u];
    lead_profile_speed = recipe ? recipe->lead_speed : 0;
    lead_profile_brightness = recipe ? brightness : -1;
    if (audio_lead_city != city || lead_seen_recall != lead_recall_serial) {
        if (audio_lead_city < CITY_COUNT && lead_seen_recall == lead_recall_serial)
            city_ghost_time_q12[audio_lead_city] = (uint32_t)(ghost_time_q24 >> 12);
        audio_lead_city = city;
        audio_lead_origin = origin;
        lead_seen_recall = lead_recall_serial;
        ghost_time_q24 = (uint64_t)city_ghost_time_q12[city] << 12;
        ghost_time_remainder = 0;
        ghost_sync_slot = ~0u;
        ghost_frames = 0;
    } else if (audio_lead_origin != origin) {
        audio_lead_origin = origin;
        ghost_sync_slot = ~0u;
        city_ghost_offset[city] = brightness - (int32_t)ghost_auto_q15;
        ghost_frames = 0;
    }
    lead_edits = origin == city ? city_lead_home[city] : city_lead_borrowed[city];
    lead_macro_offset = city_ghost_offset[city];
    /* The stored GRID shape and the straight SYNC phrase use different pitch paths. */
    bool grid=city_ghost_grid[city] && !(lead_edits&(1u<<(24+LEAD_EDIT_RATE)));
    if(grid!=ghost_grid)ghost_sync_slot=~0u;
    ghost_grid=grid;
    lead_alien = city_lead_alien[city] != 0;
}


/* Link both outputs above the soft knee so a hot kick cannot pull the image sideways. */
static inline __attribute__((always_inline)) void stereo_peak(int32_t pair[2])
{
    int32_t a=pair[0]<0?-pair[0]:pair[0],b=pair[1]<0?-pair[1]:pair[1];
    int32_t peak=a>b?a:b;
    /* Start rounding peaks at -2.7 dBFS. Retain stereo balance. */
    if(peak<=24000)return;
    peak_hold=100;
    int32_t target=24000+signed_tanh((peak-24000)*4)/4;
    int32_t gain=(target<<15)/peak;
    for(unsigned c=0;c<2;c++)pair[c]=(int32_t)(((int64_t)pair[c]*gain+16384)>>15);
}

static void audio_budget(uint32_t used,uint32_t n)
{
    static uint32_t quiet_frames;
    /* The FM-1 DAC advances one frame per 544 timer ticks at 24 MHz.
     * Preserve full-rate drums until the first load guard is insufficient. */
    const uint32_t budget=n*TICKS_PER_FRAME;
    if(compact_fx && (phase_relief || used>budget*60u/100u)){
        if(phase_relief<8)++phase_relief;
    }else if(phase_relief)--phase_relief;
    if(drum_stride==4 && !room_gain && used>budget*56u/100u)compact_fx=true;
    if(drum_stride==2 && used>budget*68u/100u)drum_rate(4);
    else if(drum_stride==1 && used>budget*72u/100u)drum_rate(2);
    if(used>budget*3u/4u)audio_lite=true;
    /* A drum-only reduction can precede the effects guard. Recover
     * either tier after eight consecutive seconds with spare capacity. */
    if(used>budget*3u/5u)quiet_frames=0;
    else if((audio_lite || drum_stride>1) && (quiet_frames+=n)>=DAC_HZ*8u){
        audio_lite=compact_fx=false;
        phase_relief=quiet_frames=0;
        drum_rate(1);
    }
}

#ifdef MDMA_PANEL_LCD
/* Measure post-delivery peaks only while the stereo meters are visible. */
static volatile bool router_meter_active;
static volatile unsigned router_peak[2];
static void router_measure(const int32_t *pcm,uint32_t frames)
{
    unsigned peak[2]={router_peak[0]*15u>>4,router_peak[1]*15u>>4};
    for(uint32_t i=0;i<frames;++i){
        for(unsigned c=0;c<2;++c){
            int32_t sample=*pcm++;
            unsigned magnitude=sample<0?0u-(unsigned)sample:(unsigned)sample;
            if(magnitude>peak[c])peak[c]=magnitude;
        }
    }
    for(unsigned c=0;c<2;++c)router_peak[c]=peak[c]>32768u?32768u:peak[c];
}
#endif

static void groove_audio(int32_t *out, uint32_t n, bool manual)
{
#ifdef MDMA_PANEL_LCD
    const uint32_t render_started=fm1_ticks();
    if(peak_hold)--peak_hold;
    for (unsigned layer = 0; layer < LAYER_COUNT; ++layer) meter_peaks[layer] = 0;
#endif
    const uint32_t cfg = groove_command;

    if (queued_city == CITY_COUNT) playing_city = active_city;
    unsigned swing_pct=city_swing[playing_city];
    voice_edits(playing_city);
    unsigned enabled=groove_enabled;
#if defined(MDMA_TARGET) && MDMA_NETWORK
    const bool solo_sample=sample_pattern.solo && !qa_source;
#else
    const bool solo_sample=false;
#endif
#ifdef MDMA_PANEL_LCD
    bool audition=preview_kit();
    if(audition && (qa_source && !qa_running)){
        draft.preview=false;audition=false;
    }
    if(audition && draft.bars<PREVIEW_WAIT)enabled|=GROOVE_DRUMS;
    const bool breaking=mix_break && !audition;
#else
    const bool breaking=mix_break;
#endif
    const bool stage=stage_enabled;
    const unsigned external = qa_source, running = qa_running;
    const unsigned bpm = external ? qa_external_bpm :
        playing_city==active_city ? cfg & 255u : groove_edits[playing_city].bpm;
    unsigned step_frames = 661500u / (bpm ? bpm : 132u);
    static uint32_t consumed_ticks, seen_start;
    const uint32_t tick_goal = qa_ticks;
    if (external && seen_start != qa_start_serial) {
        seen_start = qa_start_serial;
        consumed_ticks = 0;
        groove_remaining = groove_step = groove_bar = 0;
    }
    static unsigned current_scene, pattern_city,early_lanes,arrangement_start;
    static uint32_t patterns, origins;
    const unsigned next = (cfg >> 8) & 31u;
    unsigned lead_city = pattern_origin(enabled && (groove_step || groove_remaining) ? origins : layer_origins_command, 3);
    unsigned lead_profile = lead_city < FACTORY_COUNT ? lead_city : 0;
    bool bass_alien_active = city_bass_alien[playing_city] != 0;
    groove_lead_controls(playing_city, lead_city);
    keys_audio();
    unsigned held=enabled&GROOVE_AMB;
    if(mod_mask)for(unsigned l=0;l<6;++l)if(key_gate[l])held|=1u<<l;
    mod_advance(held,n);
    if(morph_left){
        morph_left=morph_left>n?morph_left-n:0;
        morph_fraction=(morph_left<<8)/morph_span;
    }
    manual |= key_gate[3]!=0;
    unsigned drum_vol = (cfg >> 13) & 127u, bass_vol = (cfg >> 20) & 127u;
    if (!enabled && !solo_sample && !manual_bass_inc && !external) early_lanes=groove_remaining=groove_step=groove_bar=0;
    drum_mute_tails();
    if(!(enabled&1u) || (rolling&drum_mutes)){
        for(unsigned lane=0;lane<6;lane++)if(!(enabled&1u) || drum_muted(lane)){
            rolls[lane].remaining=0;rolling&=~(1u<<lane);
        }
        if(!rolling)roll_clock=0;
    }
    if (!(enabled & 1u)) fill_queued = fill_active = false;
    if (!(enabled & 2u) || !bass_alien_active) bass_gate_frames = 0;

    /* Control targets can change at a block boundary, a stage update or a
     * drum lock. Once a ramp settles, skip the intervening six-strip scans. */
    bool refresh_mix=true;
    bool emitted=false;
    /* Recheck the glide mode at a city change. Keep hand notes on the
     * full-rate path, including the last block of their release. */
    const bool automatic_only=!manual && !lead_hand.gain && !lead_hand_previous_gate;
    bool group_allowed=audio_lite && automatic_only;
    bool grouped=group_allowed && !(lead_edits & (1u<<(24+LEAD_EDIT_GLIDE)));
    static unsigned stage_clock, elapsed;
    static bool was_stage;
    static int32_t drum_gain[2];
    static bool gain_pending;
    /* With the highest load guard, drums and the mixer share one tick.
     * Batch four DAC frames only when no sequencer boundary falls inside. */
    static unsigned break_volume=353;
    const bool steady=!breaking && break_volume==353;
    bool compact=steady && drum_stride==4 && group_allowed && !(stage_clock&3u);
    for (uint32_t i = 0; i < n; ++i) {
#ifdef MDMA_TARGET
        /* A burst of simultaneous attacks can outrun the block guard.
         * At aligned quarter boundaries apply the same batching rules as
         * at entry. Never group a hand note or a glide. */
        if(!(i&31u) && i && n==256u && !compact_fx){
            const unsigned elapsed_ticks=fm1_ticks()-render_started;
            if(elapsed_ticks>i*(TICKS_PER_FRAME*61u/100u)){
                audio_lite=true;
                group_allowed=automatic_only;
                grouped=group_allowed && !(lead_edits & (1u<<(24+LEAD_EDIT_GLIDE)));
                if(drum_stride<4u){
                    /* Skip the intermediate tier on an attack already consuming a full frame budget. */
                    drum_rate(elapsed_ticks>=i*TICKS_PER_FRAME?4u:drum_stride*2u);
                }
                else if(!room_gain)compact_fx=true;
                compact=steady && drum_stride==4 && group_allowed && !(stage_clock&3u);
            }
        }
#endif
#ifdef MDMA_RENDER
        frame=block_start+i;
#endif
        const bool step_due = external ? (running && !i && tick_goal != consumed_ticks) : !groove_remaining;
#ifdef MDMA_PANEL_LCD
        /* Join other instruments at the downbeat. With no backing track
         * the normal idle reset above makes the first step due immediately. */
        if(step_due && !groove_step && audition){
            if(--draft.bars)enabled|=GROOVE_DRUMS;
            else{
                draft.preview=audition=false;
                enabled=groove_enabled;
            }
        }
#endif
        if (step_due && (enabled || solo_sample || manual_bass_inc || external)) {
            elapsed=0;
            if (external) ++consumed_ticks;
            if (!groove_step) {
                early_lanes=0;
                fill_active = fill_queued && (enabled & 1u);
                fill_queued = false;
                const unsigned old_city=playing_city;
                current_scene = next & 3u;
                patterns = layer_patterns;
                origins = layer_origins_command;
                if (queued_city < CITY_COUNT && playing_city != queued_city) {
                    playing_city = queued_city;
                    swing_pct=city_swing[playing_city];
                    if(!external){
                        const unsigned next_bpm=groove_edits[playing_city].bpm;
                        step_frames=661500u/(next_bpm?next_bpm:132u);
                    }
                    ++city_switch_serial;
                }
#if (MDMA_BLE_INTEROP_LAB || MDMA_USB_LEAD_LAB) && (defined(MDMA_TARGET) || defined(MDMA_BLE_CLOCK_HOST_TEST))
                if(!external && (groove_enabled || solo_sample))
                    ble_clock_bar(&ble_clock_state,i,playing_city==active_city?(cfg&255u):groove_edits[playing_city].bpm);
#endif
                pattern_city = playing_city;
                if(pattern_city!=active_city)current_scene=groove_edits[pattern_city].scene;
                static SceneFlow flow;
                if((enabled || solo_sample || external)
#ifdef MDMA_PANEL_LCD
                   && !audition
#endif
                )current_scene=flow_next(&flow,groove_bar,pattern_city,current_scene);
                const unsigned group=scene_mutes[current_scene];
                if((group&64u)
#ifdef MDMA_PANEL_LCD
                   && !(audition && !groove_enabled)
#endif
                ){
                    drum_mutes=group&63u;
                    drum_mute_tails();
                    for(unsigned lane=0;lane<6;++lane)if(drum_muted(lane)){
                        rolls[lane].remaining=0;rolling&=~(1u<<lane);
                    }
                }
                /* Manual scene changes keep the current phrase position. */
                if(!groove_bar || old_city!=playing_city)arrangement_start=groove_bar;
                if(studio[MORPH_BARS] && (old_city!=playing_city || live_scene!=current_scene))
                    morph_begin(studio[MORPH_BARS]*step_frames*16);
                live_scene=current_scene;
                if (pattern_city != active_city) {
                    for (unsigned layer = 0; layer < LAYER_COUNT; ++layer) {
                        patterns=(patterns&~(7u<<(3u*layer)))|((uint32_t)layer_variation[pattern_city][layer]<<(3u*layer));
                        origins &= ~(7u << (3u * layer));
                        origins |= (uint32_t)layer_origin[pattern_city][layer] << (3u * layer);
                    }
                }
            }
            lead_city = pattern_origin(origins, 3);
            lead_profile = lead_city < FACTORY_COUNT ? lead_city : 0;
            bass_alien_active = city_bass_alien[pattern_city] != 0;
            groove_lead_controls(pattern_city, lead_city);
            grouped=group_allowed && !(lead_edits & (1u<<(24+LEAD_EDIT_GLIDE)));
            for(unsigned l=0;l<6;++l)voice_bank[l]=city_pattern_bank(pattern_origin(origins,l));
            voice_edits(pattern_city);
            const unsigned drum_variation = patterns & 7u;
            const unsigned bass_variation = (patterns >> 3) & 7u;
            GROOVE_REF(drums,city_pattern_bank(pattern_origin(origins,0)),current_scene,drum_variation);
            GROOVE_REF(bass,city_pattern_bank(pattern_origin(origins,1)),0,bass_variation);
#ifdef MDMA_PANEL_LCD
            if(vocal_beat_on && vocal_mode==VOCAL_BEAT && (enabled || (external && running)
#if defined(MDMA_TARGET) && MDMA_NETWORK
                || solo_sample
#endif
                ) && (vocal_steps>>groove_step&1u))vocal_beat_schedule(i+1,groove_step);
            panel_drum_position = ((current_scene + 4u * drum_variation) << 4) | groove_step;
#endif
#if defined(MDMA_TARGET) && MDMA_NETWORK
            if((sample_pattern.mode || !groove_step) && (enabled || solo_sample || (external && running))){
                unsigned slot=current_scene+4u*drum_variation;
                creative_step(i,groove_step,pattern_city,current_scene,
                              drums->hit[0]^live_mask(pattern_city,0,slot),bass->accent);
            }
#endif
            const uint16_t bit = (uint16_t)(1u << groove_step);
            if (enabled & 1u) {
                const unsigned slot = current_scene + 4u * drum_variation;
                step_locks(pattern_city,slot,groove_step);
                refresh_mix=true;
                const unsigned span=step_frames*(unsigned)(100+((groove_step&1u)?-1:1)*(int)swing_pct)/100u;
                for (unsigned lane = 0; lane < 6; ++lane) {
                    uint16_t hits = drums->hit[lane] ^ live_mask(pattern_city, lane, slot);
                    if (fill_active && lane == 1) hits |= (uint16_t)(0xffffu<<(16-fill_length));
                    if (fill_active && lane == 4) hits |= (uint16_t)(0xaaaau & (0xffffu<<(16-fill_length)));
                    if (lane == 1 && !drum_muted(2) && ((drums->hit[2] ^ live_mask(pattern_city, 2, slot)) & bit))
                        continue;
                    if((lane==1 || lane==4) && studio[ENERGY_INTRO+live_scene] &&
                       (pattern_hash(groove_step+lane*16+pattern_city*128)&255)<studio[ENERGY_INTRO+live_scene])
                        hits|=bit;
                    if(hits&bit){
                        const unsigned jitter=(lane==1||lane==2||lane==4)?melody_random()*265u/65536u:132u;
                        const int idx=shape_index(step_key(pattern_city,slot,lane,groove_step));
                        for(unsigned k=0;k<4;++k)drum_shape[k]=idx<0?0:step_shapes[idx].value[k];
                        if(early_lanes&(1u<<lane))continue;
                        /* Accent existing hat and percussion hits only.
                         * A live toggle, shaped step or fill takes priority. */
                        if(studio[BASS_CYCLE]>=4 && idx<0 && !fill_active && (lane==1 || lane==4) &&
                           (drums->hit[lane]&bit) && (arrangements[voice_bank[0]].accents&bit))
                            drum_shape[0]=current_scene==3?3:current_scene?2:1;
                        int onset=drum_shape[1]?132+drum_shape[1]*70:(int)jitter;
                        if(onset<0)onset=0;
                        drum_sequence(pattern_city,slot,lane,groove_step,(unsigned)onset,span);
                    }
                }
                memset(drum_shape,0,sizeof drum_shape);
                if(!voice_bank[0] && melody_random()<60293 && !drum_muted(1) && !audio_lite){
                    drum_source=1; /* The auxiliary shaker belongs to HAT. */
                    static const unsigned shaker[]={65,46,98,52};
                    drum_start(2,7200,0,110,45,65,shaker[groove_step&3],melody_random()*265u/65536u,0,4,0);
                }
            }
            if ((enabled & 2u)||manual_bass_inc) {
                const unsigned pos=16u*groove_bar+groove_step;
                const CityTimbre *t=&city_timbres[voice_bank[1]];
                const unsigned env=t->env>>16, decay=(unsigned)(t->dec>>16)*441u/10;
                const unsigned wave=(32767-lead_sin((pos<<26)+0x40000000u));
                int custom=melody_value(pattern_city,1,bass_variation,groove_step);
                unsigned cycle=studio[BASS_CYCLE],velocity=0;
                if(cycle && !manual_bass_inc && !bass_alien_active && custom==STEP_AUTO)
                    custom=bass_phrase(voice_bank[1],current_scene,bass_variation,
                        cycle>=4?pos-16u*arrangement_start:pos,harmonic_controls,cycle,&velocity);
#ifdef MDMA_RENDER
                if(custom!=STEP_TIE)end_gate(1);
#endif
                melody_midi_step(0,custom);
                if(custom!=STEP_TIE)bass_step_rest=custom==STEP_REST;
                if(!manual_bass_inc && custom!=STEP_AUTO){
                    if(velocity)bass_strike((unsigned)custom,velocity,step_frames,decay,env);
                    else if(custom>0){
                        bool fresh=!acid.held || !acid.gain || acid.target_gain==0;
                        acid.held=true;
                        acid_note(groove_inc((unsigned)custom-24),240,1200,decay*5/2,450,fresh,1985,353,5033165,0,0);
                    }
                }else if(manual_bass_inc||bass_alien_active){
                    acid.held=false;
                    const unsigned pulse=pos&31u;
                    const int note=city_alien_bass[pulse];
                    if(manual_bass_inc?((0x4949u>>groove_step)&1u):note>=0){
                        bool slide=!manual_bass_inc&&((CITY_ALIEN_SLIDES>>pulse)&1);
                        unsigned cut=manual_bass_inc?(unsigned)t->cut>>16:300u+16*bass_variation+250u*wave/65536;
                        unsigned top=cut+env*((pulse&3)?100:140)/100;
                        unsigned inc=manual_bass_inc?manual_bass_inc:groove_inc(lead_scale_degree(note,harmonic_controls)-12);
                        acid_note(inc,cut,top>2400?2400:top,(pulse&3)?decay:decay*7/10,380,!slide,slide?2205:0,353,
                            (pulse&3)?6039798:8388608,step_frames*(slide?100:136)/100,0);
                    }
                }else{
                    const bool fresh=!acid.held;
                    acid.held=true;
                    const bool follows=bass_variation!=0 || pattern_origin(origins,1)!=pattern_city;
                    const bool note=follows && bass->note[groove_step]>=0;
                    if(fresh||note||!(pos&3)){
                        const unsigned degree=city_hold_bass[(pos/CITY_HOLD_LENGTH)%4];
                        const unsigned inc=note?groove_inc(groove_pitch(12+(unsigned)bass->note[groove_step])+9):
                            follows && !fresh?acid.goal_inc:groove_inc(lead_scale_degree(degree,harmonic_controls)-12);
                        const unsigned cut=240u+420u*wave/65536;
                        unsigned top=cut+env*(note&&(bass->accent&bit)?125:groove_step==0?110:70)/100;
                        acid_note(inc,cut,top>2000?2000:top,decay*5/2,450,fresh,fresh?3969:note&&!(bass->slide&bit)?1985:6174,1323,5033165,0,0);
                    }
                }
#ifdef MDMA_RENDER
                if(custom>0 && !manual_bass_inc)track_gate(1);
#endif
            }
            early_lanes=0;
            const unsigned period = step_frames;
            const unsigned swing = period * swing_pct / 100u;
            groove_remaining = (groove_step & 1u) ? period - swing : period + swing;
            int reply=0;
            if (enabled & GROOVE_LEAD) {
                lead_step = 16u * groove_bar + groove_step;
                unsigned variation=(patterns>>9)&7u;
                unsigned style=variation==0?0:variation==1?1:variation==2?2:3;
                int custom=melody_value(pattern_city,3,variation,groove_step);
                unsigned velocity=100,mode=studio[PHRASE_MODE];
                if(mode && !lead_alien){
                    scene_lead_degree=0;
                    if(custom==STEP_AUTO){
                        PhraseStep phrase=phrase_step(voice_bank[3],current_scene,variation,
                            mode>=4?lead_step-16u*arrangement_start:lead_step,harmonic_controls,mode);
                        custom=phrase.note;
                        velocity=phrase.velocity;
                        reply=phrase.reply;
                    }
                    if(custom>0)scene_lead_gain=(velocity*32768u+99u)/100u;
                }else{
                    scene_lead_gain=style==1 && !(groove_step&2u)?11796u:32768u;
                    scene_lead_degree=scene_lead_note(voice_bank[3],style,variation,lead_step,ghost_grid);
                }
                melody_midi_step(1,custom);
                if(custom!=STEP_TIE){
                    lead_step_rest=custom==STEP_REST;
                    if(!lead_step_rest)mod_trigger(3,velocity);
                    if(!mode || lead_alien || !lead_step_rest)
                        sequenced_lead_pitch=custom>0?groove_inc((unsigned)custom-24):0;
                }else if(!sequenced_lead_pitch)
                    sequenced_lead_pitch=(uint32_t)lead_ghost.target_pitch;
                lead_ghost_advance(period, lead_profile, harmonic_controls);
#ifdef MDMA_RENDER
                if(custom!=STEP_TIE)end_gate(3);
                if(!lead_step_rest && custom!=STEP_TIE)
                    note_event(3,lead_ghost.target_pitch,scene_lead_gain*100u/32768u,0);
#endif
            }
            unsigned generated=enabled;
            for(unsigned lane=2;lane<4;lane++){
                unsigned layer=lane==2?2:5;
                if(!(enabled&(1u<<layer)))continue;
                int value=melody_value(pattern_city,layer,(patterns>>(3*layer))&7u,groove_step);
                melody_midi_step(lane,layer==2 && value==STEP_AUTO && reply?reply:value);
                if(value==STEP_AUTO)continue;
                generated&=~(1u<<layer);
                if(layer==2)pluck_delay=0;
                if(value>0)hit_start(layer==5,groove_inc(value-24),step_frames*2,800,64,voice_bank[layer]);
            }
            melody_step(current_scene, patterns, origins, groove_step, 16u * groove_bar + groove_step,
                        step_frames, generated);
            /* Run the stock generator first to keep Sparks and drums in sync.
             * A reply can replace only an automatic Pluck on this step. */
            if(reply && (generated&GROOVE_PLUCK)){
                pending_pluck.inc=groove_inc((unsigned)reply-24);
                pending_pluck.len=step_frames*2;
                pending_pluck.vel=studio[PLUCK_REPLY]*7u;
                pending_pluck.profile=voice_bank[2];
                pluck_delay=1;
            }
            groove_step = (groove_step + 1u) & 15u;
            if (!groove_step) ++groove_bar;
            lead_step = 16u * groove_bar + groove_step;
        }
        if((enabled&1u) && !external && groove_remaining==706 && groove_step!=0){
            const unsigned slot=current_scene+4u*(patterns&7u);
            GROOVE_REF(pat,voice_bank[0],current_scene,patterns&7u);
            for(unsigned lane=0;lane<6;++lane){
                int idx=shape_index(step_key(pattern_city,slot,lane,groove_step));
                if(idx<0 || step_shapes[idx].value[1]>=-1)continue;
                uint16_t hits=pat->hit[lane]^live_mask(pattern_city,lane,slot);
                if(!(hits&(1u<<groove_step)))continue;
                if(lane==1 && !drum_muted(2) && ((pat->hit[2]^live_mask(pattern_city,2,slot))&(1u<<groove_step)))continue;
                for(unsigned k=0;k<4;++k)drum_shape[k]=step_shapes[idx].value[k];
                unsigned span=step_frames*(unsigned)(100+((groove_step&1u)?-1:1)*(int)swing_pct)/100u;
                drum_sequence(pattern_city,slot,lane,groove_step,838+drum_shape[1]*70,span);
                early_lanes|=1u<<lane;
            }
            memset(drum_shape,0,sizeof drum_shape);
        }
        const bool batch=compact && grouped && !(stage_clock&3u) && n-i>=4 &&
            (external || !groove_remaining || (groove_remaining>=4 &&
            !(groove_remaining>706 && groove_remaining<710)));
        const unsigned frames=batch?4:1;
        if ((enabled || solo_sample || manual_bass_inc) && !external) groove_remaining-=frames;
        if (stage && (!was_stage || !(stage_clock & 127u))) {
            const unsigned step=(16u*groove_bar+groove_step-1u)&31u;
            const uint32_t phase=(step<<27)+(uint32_t)(((elapsed<step_frames?elapsed:step_frames)*32768u/step_frames)<<12);
            stage_update(phase,enabled);
            refresh_mix=true;
        }
        /* Under load, advance the same exponential ramp every 64 or 128 frames.
         * The event still takes effect at the next control tick. */
        if(!(stage_clock&(compact_fx?127u:audio_lite?63u:15u)) && (refresh_mix || mixer_moving)){
            mixer_slew();
            gain_pending=true;
            refresh_mix=false;
        }
        was_stage=stage;
        stage_clock+=frames;
        if(elapsed<step_frames)elapsed+=frames;
        stage_spark_remaining=stage_spark_remaining>frames?stage_spark_remaining-frames:0;
        const int32_t drums=drum_sample_run(batch);
        if(batch && rolling){
            /* Skip the remaining DAC frames only when no roll is due. */
            if(roll_due-roll_clock>=3u)roll_clock+=3;
            else for(unsigned t=1;t<4;++t)drum_roll_tick();
        }
        duck_left=duck_left>frames?duck_left-frames:0;
        const int32_t drum_sample=drums*(int32_t)drum_vol/100;
        int32_t lead=0;
        if((enabled&GROOVE_LEAD) || manual || lead_hand.gain || lead_ghost.gain){
            const bool automatic=(enabled&GROOVE_LEAD)!=0 && !lead_step_rest;
            if(!grouped)lead=lead_render(automatic,manual,lead_profile,harmonic_controls);
            else if(!(stage_clock&3u))lead=lead_group(lead_profile,harmonic_controls,automatic);
        }
        else if(!(stage_clock&31u)){
            /* Keep the Ghost and knob smoothing alive at control rate. */
            lead_edit_frames=0;
            lead_update_edits();
            if(ghost_frames<=32u){
                lead_ghost_advance(GHOST_CONTROL_FRAMES,lead_profile,harmonic_controls);
                ghost_frames+=GHOST_CONTROL_FRAMES;
            }
            ghost_frames-=32u;
        }
        static int32_t drum_sum,lead_sum,room_sum,delay_sum,mixed[2],slope[2];
        static int32_t dry_base,dry_step;
        drum_sum+=drum_sample*(int)frames;lead_sum+=lead;
        room_sum+=drum_send_r*(int)frames;delay_sum+=drum_send_d*(int)frames;
        synth_duck_left=synth_duck_left>frames?synth_duck_left-frames:0;
        if(!(stage_clock&3u)){
            int32_t db[2]={0},bb[2]={0},sb[2]={0},next_out[2]={0};
            /* Slew the timbre controls over up to 11.6 ms. */
            if(!(stage_clock&15u)){
                int body=studio[BASS_BODY]-bass_body,tri=studio[LEAD_TRIANGLE]-lead_triangle;
                bass_body+=body>4?4:body< -4?-4:body;
                lead_triangle+=tri>4?4:tri< -4?-4:tri;
            }
            const int32_t drum_low=drum_sum/4;
            dry_step=(drum_low-dry_base)/4;
            const int32_t drum_vol_ctrl=heard_mix[0]&127;
            mix_room_send=compact_fx?0:room_sum*drum_vol_ctrl/(4*127);
            mix_delay_send=delay_sum*drum_vol_ctrl/(4*127);
            int32_t drum_bus=drum_low;
            if(studio[DRUM_BODY])drum_bus=strip_color(0,drum_bus,studio[DRUM_BODY]);
            if(studio[TRANSIENT] && !compact_fx){
                /* Emphasize the onset, not every high-frequency cycle. */
                static int32_t fast,slow;
                int32_t magnitude=drum_low<0?-drum_low:drum_low;
                fast+=(magnitude-fast)>>3;
                slow+=(magnitude-slow)>>7;
                int32_t pulse=fast>slow?fast-slow:0;
                if(pulse>4096)pulse=4096;
                int32_t lift=pulse*studio[TRANSIENT]>>12;
                drum_bus=qa_clip16(drum_bus+drum_bus*lift/256);
            }
            qa_layer(0,drum_bus,drum_bus,&db[0],&db[1]);
            bass_duck=duck_attack(bass_duck,duck_left);
            synth_duck=duck_attack(synth_duck,synth_duck_left);
            int32_t bass_sample=acid_render(((enabled&2u)&&!bass_step_rest)||manual_bass_inc)*(int32_t)bass_vol/100;
            if(studio[BASS_BITE])bass_sample=strip_color(1,bass_sample,studio[BASS_BITE]);
            if(bass_sample||acid.gain)qa_layer(1,bass_sample,bass_sample,&bb[0],&bb[1]);
            /* A short treble shelf after decimation leaves the oscillator
             * and its pitch trajectory intact. */
            static int32_t previous_lead;
            const int32_t lead_bus=lead_sum/4;
            int32_t silk=lead_bus+(previous_lead-lead_bus)/8;
            if(studio[LEAD_EDGE])silk=strip_color(3,silk,studio[LEAD_EDGE]);
            previous_lead=lead_bus;
            if(silk)qa_layer(3,silk,silk,&sb[0],&sb[1]);
            if((enabled&(GROOVE_PLUCK|GROOVE_AMB|GROOVE_SPARKS)) || melody_sounding())
                melody_sample(enabled,&sb[0],&sb[1]);
            if(synth_duck){
                const int gain=32768-(int)duck_reduction(synth_duck,11025,11469);
                for(unsigned c=0;c<2;++c)sb[c]=sb[c]*gain>>15;
            }
            master_mix(playing_city,3u*step_frames/4u,db,bb,sb,next_out);
            if(studio[HP_CUT] || studio[MONO_LOW] || studio[AIR] || studio[TRIM])finish_pair(next_out);
            if(batch)stereo_peak(next_out);
            for(unsigned c=0;c<2;++c)slope[c]=(next_out[c]-mixed[c])/4;
            drum_sum=lead_sum=room_sum=delay_sum=0;
            /* At the mixer rate the dry drum detail is already in next_out.
             * Interpolate the limited stereo pair to the four DAC frames. */
            if(batch){
                dry_base=drum_low;
#ifdef __clang__
#pragma clang loop unroll(full)
#endif
                for(unsigned c=0;c<2;++c){
                    int32_t start=mixed[c], step=slope[c];
                    out[2*i+c]+=start+step;
                    out[2*i+c+2]+=start+2*step;
                    out[2*i+c+4]+=start+3*step;
                    out[2*i+c+6]+=next_out[c];
                    emitted|=next_out[c]>3 || next_out[c]<-3;
                    mixed[c]=next_out[c];
                }
                i+=3;
                continue;
            }
            /* Apply a changed strip on the next mixer tick. */
            if(gain_pending){
                gain_pending=false;
                const unsigned ctl=heard_mix[0],vol=ctl&127u,pan=(ctl>>8)&127u,flt=(ctl>>16)&127u;
                const int gain=flt>=64?vol*256/127:vol*4*(int)flt/127;
                const int hi=eq_gain[(eq_controls[0]>>24)&15];
                drum_gain[0]=pan>64?gain*(127-(int)pan)/63:gain;
                drum_gain[1]=pan<64?gain*(int)pan/64:gain;
                drum_gain[0]=drum_gain[0]*hi/4096;
                drum_gain[1]=drum_gain[1]*hi/4096;
            }
        }
        dry_base+=dry_step;
        int32_t result[2];
        for(unsigned c=0;c<2;++c){
            mixed[c]+=slope[c];
            const int32_t x=mixed[c]+((drum_sample-dry_base)*drum_gain[c]>>8);
            result[c]=x;
        }
        stereo_peak(result);
        if(breaking){
            if(break_volume)--break_volume;
        }else if(break_volume<353)++break_volume;
        if(break_volume!=353){
            for(unsigned c=0;c<2;++c)result[c]=result[c]*(int32_t)break_volume/353;
        }
        for(unsigned c=0;c<2;++c){
            emitted|=result[c]>3 || result[c]<-3;
            out[i*2+c]+=result[c];
        }
    }
    delivery(out,n);
#ifdef MDMA_PANEL_LCD
    vocal_render(out,n);
    if(router_meter_active)router_measure(out,n);
    for (unsigned layer = 0; layer < LAYER_COUNT; ++layer) {
        const unsigned decay = (panel_pcm_peaks[layer] * 15u) >> 4;
        panel_pcm_peaks[layer] = decay > meter_peaks[layer] ? decay : meter_peaks[layer];
    }
#endif
#ifdef MDMA_PANEL_LCD
    if(scope_active)scope_capture(out,n);
    audio_budget(fm1_ticks()-render_started,n);
#endif
    if(emitted)++audio_activity_serial;
    city_ghost_time_q12[audio_lead_city] = (uint32_t)(ghost_time_q24 >> 12);
    groove_sounding = enabled || acid.gain || key_pending || manual_bass_inc || drum_live || melody_sounding() ||
                      lead_ghost.gain || lead_hand.gain;
}


static void groove_buttons(uint32_t buttons)
{
    static unsigned before_break = GROOVE_ALL;
    if (buttons & (1u << BTN_HOME)) {
        if (groove_enabled) {before_break = groove_enabled; groove_enabled = 0;}
        else groove_enabled = before_break;
        return;
    }
    unsigned mask = groove_enabled;
    if (buttons & (1u << BTN_PLAY)) mask ^= GROOVE_DRUMS | GROOVE_BASS;
    if (buttons & (1u << BTN_FX)) mask ^= GROOVE_DRUMS;
    if (buttons & (1u << BTN_SEQ)) mask ^= GROOVE_BASS;
    if (buttons & (1u << BTN_EDIT)) mask ^= GROOVE_PLUCK;
    if (buttons & (1u << BTN_LFO)) mask ^= GROOVE_LEAD;
    if (buttons & (1u << BTN_ENV)) mask ^= GROOVE_AMB;
    groove_enabled = mask;
}
