static int32_t lead_sin(uint32_t phase);
/* SPDX-License-Identifier: GPL-3.0-only */

/* Lab controls, clock handoff and bounded stereo echo. */
static volatile unsigned qa_source, qa_running;
#if MDMA_BLE_INTEROP_LAB || MDMA_USB_LEAD_LAB
#if MDMA_BLE_INTEROP_LAB && MDMA_USB_LEAD_LAB
#error Select one MIDI clock leader profile
#endif
/* The two isolated profiles reuse the same producer and session flag. */
static volatile uint8_t ble_clock_leader;
#endif
static volatile uint32_t qa_ticks, qa_start_serial, qa_external_bpm = 132;
#include "mdma_mod.c"
static unsigned qa_ready_mask = 63;
static bool learn_armed;
static unsigned learn_target;
static uint8_t learned_cc[8]; /* CC + 1, zero means unassigned. */
static unsigned clock_gap_max,clock_jitter_max,clock_gaps,clock_previous_gap;
static void clock_measure(unsigned gap)
{
    if(gap>clock_gap_max)clock_gap_max=gap;
    if(clock_previous_gap){
        unsigned delta=gap>clock_previous_gap?gap-clock_previous_gap:clock_previous_gap-gap;
        if(delta>clock_jitter_max)clock_jitter_max=delta;
        if(gap>clock_previous_gap+clock_previous_gap/2)++clock_gaps;
    }
    clock_previous_gap=gap;
}
static uint32_t qa_last_clock, qa_beat_clock;
static unsigned qa_beat_count;
static bool qa_clock_seen, qa_save_pending;
#if MDMA_BLE_INTEROP_LAB || MDMA_USB_LEAD_LAB
/* Foreground arrival-time estimate. Keep the last DSP rate separate so
 * invalidating the display/capture estimate cannot retime the renderer. */
static unsigned qa_measured_bpm;
static unsigned qa_tempo(void)
{
    return qa_running && qa_clock_seen && fm1_ms-qa_last_clock<=70u?qa_measured_bpm:0;
}
static void qa_measure_pulse(void)
{
    const unsigned gap=fm1_ms-qa_last_clock;
    const unsigned prev=clock_previous_gap;
    if(qa_beat_count){
        clock_measure(gap);
        if(gap<8 || gap>70 || (prev && (gap>prev+prev/2 || prev>gap+gap/2))){
            qa_measured_bpm=qa_beat_count=0;
            clock_previous_gap=0;
        }
    }
    if(qa_beat_count==24){
        const uint32_t elapsed=fm1_ms-qa_beat_clock;
        qa_measured_bpm=elapsed>=250 && elapsed<=1500?(60000u+elapsed/2)/elapsed:0;
        if(qa_measured_bpm>=60)qa_external_bpm=qa_measured_bpm;
        qa_beat_count=0;
    }
    if(!qa_beat_count++)qa_beat_clock=fm1_ms;
}
#else
#define qa_tempo() qa_external_bpm
#endif
typedef struct {
    unsigned phase;
    int32_t phase_state[2][4];
    int32_t phase_coeff;
    unsigned phase_count;
    int32_t sat_input[2],sat_residual[2];
    bool phase_active; /* resets at zero wet */
} LayerEffects;

static LayerEffects layer_effects[LAYER_COUNT+2] __attribute__((section(".pool")));

static int32_t mix_delay_send,mix_room_send;
enum { MIX_VOL, MIX_PAN, MIX_FLT, MIX_RES, MIX_CONTROLS };
enum { FX_REV, FX_DLY, FX_PHS, FX_SAT, FX_CONTROLS };
static uint8_t panel_mix[CITY_COUNT][6][4], panel_fx[CITY_COUNT][LAYER_COUNT][FX_CONTROLS];
/* Gain indices 0..15 represent -9..+6 dB. */
enum { EQ_FLAT=9 };
static uint8_t panel_eq[CITY_COUNT][LAYER_COUNT][4];
static volatile uint32_t eq_controls[LAYER_COUNT];
static volatile uint16_t panel_kick[CITY_COUNT][32], panel_drum[CITY_COUNT][5][32];

static uint16_t drum_edit_mask(unsigned city, unsigned lane, unsigned slot)
{
    return lane == 0 ? panel_kick[city][slot] : panel_drum[city][lane - 1u][slot];
}
static volatile uint32_t mix_controls[6], fx_controls[LAYER_COUNT];

static uint32_t pack_controls(const uint8_t *v)
{
    return v[0] | (uint32_t)v[1]<<8 | (uint32_t)v[2]<<16 | (uint32_t)v[3]<<24;
}

#ifdef MDMA_PANEL_LCD
static bool gesture_active;
static int live_gesture[4];
static void live_wet_offsets(uint32_t *target,unsigned layer)
{
    strip_add(target,4+FX_DLY,live_gesture[1]/(layer<2?3:2));
    strip_add(target,4+FX_REV,live_gesture[2]/(layer<2?3:2));
    strip_add(target,4+FX_SAT,live_gesture[3]/2);
}
#endif
static void panel_publish_layer(unsigned layer)
{
    uint32_t target[]={pack_controls(panel_mix[active_city][layer]),
                       pack_controls(panel_fx[active_city][layer])};
#ifdef MDMA_PANEL_LCD
    /* Apply the performance offsets only to the mixer's smoothed targets.
     * The source rows remain available for saves, MIDI edits and A/B recall.
     * Keep some body in the rhythm section during a bright sweep. */
    if(gesture_active){
        const int tone=live_gesture[0];
        strip_add(target,MIX_FLT,tone/(layer<2 && tone>0?4:2));
        live_wet_offsets(target,layer);
    }
#endif
    mix_controls[layer]=target[0];
    eq_controls[layer]=pack_controls(panel_eq[active_city][layer]);
    fx_controls[layer]=target[1];
}
static void panel_publish(void)
{
    for(unsigned layer=0;layer<LAYER_COUNT;layer++)panel_publish_layer(layer);
}
static void panel_defaults(void)
{
    mod_defaults();
    for(unsigned city=0;city<CITY_COUNT;city++) {
        city_ghost_grid[city]=1;
        for(unsigned layer=0;layer<6;layer++){
            panel_mix[city][layer][MIX_VOL]=102;
            panel_mix[city][layer][MIX_PAN]=64;
            panel_mix[city][layer][MIX_FLT]=64;
            panel_mix[city][layer][MIX_RES]=64;
        }
        memset(panel_eq[city],EQ_FLAT,sizeof panel_eq[city]);
        memset(panel_fx[city], 0, sizeof panel_fx[city]);
    }
    panel_publish();
}

#include "mdma_mix_tables.h"
static volatile bool stage_enabled;
static volatile bool audio_lite,compact_fx;
/* The last guard is entered only after the regular compact path has
 * been measured. Crossfade the insert phaser to dry over 8 blocks. */
static volatile unsigned phase_relief;
static unsigned drum_stride=1;
static uint32_t stage_mix[LAYER_COUNT], stage_fx[LAYER_COUNT];
static volatile unsigned listen_mask=63;
static uint32_t heard_mix[6],heard_fx[6];
static bool slew_ready, mixer_moving;
static int8_t drum_lock[4];
static const int eq_gain[16]={1453,1631,1830,2053,2303,2584,2900,3254,3651,4096,4596,5157,5786,6492,7284,8173};
/* Compute the differences between adjacent band gains at control rate.
 * The two channels share coefficients but keep independent split states. */
typedef struct { int32_t low,mid,high,direct; } EqWeights;
static EqWeights heard_eq[LAYER_COUNT];
static int32_t shelf_gain[LAYER_COUNT];
static EqWeights eq_weights(uint32_t controls)
{
    int g0=eq_gain[controls&15], g1=eq_gain[(controls>>8)&15];
    int g2=eq_gain[(controls>>16)&15], g3=eq_gain[(controls>>24)&15];
    return (EqWeights){g0-g1,g1-g2,g2-g3,g3};
}
/* Keep the bass and kick close. Put the pluck in front of its repeats,
 * widen the ambience and give sharp transients a shorter spatial tail. */
typedef struct { int32_t room,delay; } SendGain;
static SendGain sends[LAYER_COUNT];
static SendGain send_gain(unsigned layer,uint32_t effects)
{
    static const int room[]={0,9,21,25,38,18},delay[]={0,12,36,16,3,5};
    return (SendGain){(room[layer]*127+65*(int)(effects&127))*32768/12700,
        (delay[layer]*127+65*(int)((effects>>8)&127))*32768/12700};
}
/* Capture the audible strip once, at a bar boundary. Pattern selection
 * is discrete. Interpolate the continuous destinations at block rate. */
static uint32_t morph_from[6][2];
static unsigned morph_left,morph_span,morph_fraction;
static void morph_begin(unsigned frames)
{
    for(unsigned l=0;l<6;l++){
        morph_from[l][0]=heard_mix[l];
        morph_from[l][1]=heard_fx[l];
    }
    morph_left=morph_span=frames;
    morph_fraction=256;
}
#ifdef MDMA_PANEL_LCD
/* A word is published in a single store. Bit 31 marks a recorded scene,
 * including the all-dry setting. Project and backup layouts stay unchanged. */
static volatile uint32_t scene_fx[CITY_COUNT][4][LAYER_COUNT+2];
static unsigned fx_scene(void)
{
    return (groove_enabled || qa_running)?live_scene&3u:groove_edits[active_city].scene&3u;
}
static uint32_t scene_effects(unsigned layer){return scene_fx[active_city][fx_scene()][layer];}
#endif
static void mixer_slew(void)
{
    static uint32_t state[6][8],previous[6][2],previous_eq[LAYER_COUNT];
    static bool moving[6];
    mixer_moving=false;
    for(unsigned l=0;l<6;++l){
        const uint32_t eq=eq_controls[l];
        if(!slew_ready || eq!=previous_eq[l]){
            previous_eq[l]=eq;
            shelf_gain[l]=eq_gain[eq&15]-eq_gain[eq>>24&15];
            heard_eq[l]=eq==0x09090909u?(EqWeights){0}:eq_weights(eq);
        }
        uint32_t target[]={stage_enabled?stage_mix[l]:mix_controls[l],stage_enabled?stage_fx[l]:fx_controls[l]};
#ifdef MDMA_PANEL_LCD
        uint32_t recorded=scene_effects(l);
        if(recorded){
            target[1]=recorded&0x7f7f7f7fu;
            if(gesture_active)live_wet_offsets(target,l);
        }
#endif
        if(!l && (groove_enabled&1u)){
            for(unsigned k=0;k<4;k++)if(drum_lock[k]){
                unsigned shift=((k+2)&3)*8;
                uint32_t *word=target+k/2;
                int v=(int)((*word>>shift)&127u)+drum_lock[k]*6;
                *word=(*word&~(255u<<shift))|((unsigned)(v<0?0:v>127?127:v)<<shift);
            }
        }
        const int energy=studio[ENERGY_INTRO+live_scene];
        if(energy){
            strip_add(target,2,energy/4);
            strip_add(target,4,energy/5);
            strip_add(target,7,energy/6);
        }
        if(studio[VELOCITY] && (l==1 || l==3 || l==4)){
            const int vol=target[0]&127;
            strip_add(target,0,vol*((int)mod_velocity[l]-100)*studio[VELOCITY]/12700);
        }
        if(morph_left){
            for(unsigned k=1;k<=5;++k){
                const unsigned shift=(k&3)*8;
                const int start=morph_from[l][k/4]>>shift&127;
                const int end=target[k/4]>>shift&127;
                strip_add(target,k,(start-end)*(int)morph_fraction/256);
            }
        }
        if(mod_mask&(1u<<l))mod_mix(l,target);
        if(!(listen_mask&(1u<<l)))target[0]&=~255u;
        if(slew_ready && !moving[l] && previous[l][0]==target[0] && previous[l][1]==target[1])continue;
        previous[l][0]=target[0];previous[l][1]=target[1];moving[l]=false;
        uint32_t result[2]={0};
        for(unsigned k=0;k<8;++k){
            unsigned shift=(k&3u)*8u, goal=((target[k>>2]>>shift)&127u)<<12;
            int diff=(int)goal-(int)state[l][k];
            if(!slew_ready || (diff<32 && diff> -32))state[l][k]=goal;
            else {state[l][k]+=(compact_fx?diff*3525/16384:diff*(audio_lite?3737:977)/32768);mixer_moving=moving[l]=true;}
            result[k>>2]|=((state[l][k]+2048u)>>12)<<shift;
        }
        heard_mix[l]=result[0];heard_fx[l]=result[1];
        sends[l]=send_gain(l,result[1]);
    }
    slew_ready=true;
}
static unsigned stage_spark_len, stage_spark_remaining;
static int stage_spark_side = 1;

typedef struct {
    int32_t s1[2], s2[2];
    int32_t a1, a2, a3;
    unsigned key;
} MixFilter;
static MixFilter mix_filter[LAYER_COUNT];
/* At maximum load retain the cutoff and dry blend. The filter history
 * remains in Q8 so the resonant path can resume without resetting. */
static inline __attribute__((always_inline)) int32_t guard_filter(int32_t input,unsigned filter,MixFilter *m,unsigned ch)
{
    m->s1[ch]=0;
    if(filter==64){m->s2[ch]=0;return input;}
    int32_t low=m->s2[ch];
    low+=(int32_t)(((int64_t)(input*256-low)*mix_pole[filter])>>15);
    m->s2[ch]=low;
    int32_t diff=filter<64?(low>>8)-input:-(low>>8);
    return input+(int32_t)(((int64_t)diff*mix_wet[filter])>>15);
}

static int32_t qa_filter(int32_t input, unsigned filter, unsigned resonance, MixFilter *m, unsigned ch)
{
    if (filter == 64) {
        m->s1[ch]=m->s2[ch]=0;
        return input;
    }
    if(phase_relief==8)return guard_filter(input,filter,m,ch);
    const unsigned key = 1u + filter + (resonance<<8);
    if (key != m->key) {
        const int32_t g=mix_g[filter], k=mix_damp[resonance];
        const int32_t denom=65536+(int32_t)(((int64_t)g*(g+k))>>16);
        m->a1=(int32_t)(2147483647u/(unsigned)denom);
        m->a2=(int32_t)(((int64_t)g*m->a1)>>16);
        m->a3=(int32_t)(((int64_t)g*m->a2)>>16);
        m->key=key;
    }
    const int32_t v3=input*256-m->s2[ch];
    const int32_t band=(int32_t)(((int64_t)m->a1*m->s1[ch]+(int64_t)m->a2*v3)>>15);
    const int32_t low=m->s2[ch]+(int32_t)(((int64_t)m->a2*m->s1[ch]+(int64_t)m->a3*v3)>>15);
    m->s1[ch]=2*band-m->s1[ch];
    m->s2[ch]=2*low-m->s2[ch];
    const int32_t filtered=filter<64?low/256:input-low/256-(int32_t)(((int64_t)mix_damp[resonance]*band)>>24);
    return input+(int32_t)(((int64_t)(filtered-input)*mix_wet[filter])>>15);
}
#ifdef MDMA_PANEL_LCD
static volatile bool panel_meter_active;
static unsigned meter_peaks[LAYER_COUNT];
static volatile unsigned panel_pcm_peaks[LAYER_COUNT];
static volatile unsigned panel_drum_position = ~0u;
#endif

static inline __attribute__((always_inline)) void qa_effects(LayerEffects *fx, uint32_t effects, int32_t *left, int32_t *right);

/* Three complementary one-pole splits at 11.025 kHz. At unity their
 * four components sum to the input sample exactly. */
static int32_t eq_state[LAYER_COUNT+2][2][3];
static inline __attribute__((always_inline)) int32_t layer_eq(unsigned layer,unsigned channel,int32_t input,const EqWeights *w)
{
    int32_t *state=eq_state[layer][channel];
    state[0]+=(int32_t)(((int64_t)(input-state[0])*2740)>>15);
    state[1]+=(int32_t)(((int64_t)(input-state[1])*10548)>>15);
    state[2]+=(int32_t)(((int64_t)(input-state[2])*24576)>>15);
    int64_t sum=(int64_t)state[0]*w->low+(int64_t)state[1]*w->mid
        +(int64_t)state[2]*w->high+(int64_t)input*w->direct;
    return (int32_t)(sum>>12);
}

static inline __attribute__((always_inline)) int32_t sat_residual(int32_t x,unsigned drive);

/* Use the same low shelf, cutoff and gain as the final protection tier.
 * Keep the two Sparks channels separate and process mono strips once. */
static inline __attribute__((always_inline)) int32_t guarded_strip(unsigned layer,unsigned ch,
    int32_t x,unsigned vol,unsigned filter,const EqWeights *eq)
{
    if(eq->direct){
        const int gain=shelf_gain[layer];
        int32_t *v=eq_state[layer][ch];
        v[0]+=(x-v[0])>>3;
        v[1]=v[2]=x;
        x=(int32_t)(((int64_t)x*eq->direct+(int64_t)v[0]*gain)>>12);
    }
    x=guard_filter(x,filter,&mix_filter[layer],ch);
    return x*(int32_t)vol/127;
}

static inline __attribute__((always_inline)) int32_t guarded_drive(LayerEffects *fx,unsigned ch,
    int32_t x,unsigned drive)
{
    int32_t residual=drive?sat_residual(x,drive):0;
    fx->sat_input[ch]=x;
    fx->sat_residual[ch]=residual;
    return x+(drive==127?residual:residual*(int32_t)drive/127);
}

static inline __attribute__((always_inline)) void qa_layer(unsigned layer, int32_t l, int32_t r, int32_t *left, int32_t *right)
{
    const bool guarded=phase_relief==8 && slew_ready;
    const bool stereo=layer==5 || (layer==4 && !compact_fx && studio[AMB_WIDTH]);
    const EqWeights *eq=&heard_eq[layer];
    LayerEffects *fx=&layer_effects[layer];
    unsigned pan;
    if(guarded){
        const uint32_t values=heard_mix[layer],effects=heard_fx[layer];
        const unsigned vol=values&127u,filter=(values>>16)&127u;
        pan=(values>>8)&127u;
        l=guarded_strip(layer,0,l,vol,filter,eq);
        if(stereo)r=guarded_strip(layer,1,r,vol,filter,eq);
        /* The phaser has finished fading. Preserve its reset and keep
         * the saturation history warm for the return to full quality. */
        if(fx->phase_active || (effects && (l || (stereo && r) || (groove_enabled&(1u<<layer))))){
            if(fx->phase_active){
                memset(fx->phase_state,0,sizeof fx->phase_state);
                fx->phase_active=false;
            }
            l=guarded_drive(fx,0,l,effects>>24);
            if(stereo)r=guarded_drive(fx,1,r,effects>>24);
        }
        if(!stereo)r=l;
        const int32_t mono=stereo?(l+r)*181/256:l;
        mix_delay_send+=(int32_t)(((int64_t)mono*sends[layer].delay)/32768);
    }else{
        const uint32_t values=slew_ready?heard_mix[layer]:mix_controls[layer];
        const uint32_t effects=slew_ready?heard_fx[layer]:fx_controls[layer];
        pan=(values>>8)&127u;
        const unsigned vol=values&127u,filter=(values>>16)&127u,res=values>>24;
        if(eq->direct){
            l=layer_eq(layer,0,l,eq);
            if(stereo)r=layer_eq(layer,1,r,eq);
        }
        l=qa_filter(l,filter,res,&mix_filter[layer],0);
        if(stereo)r=qa_filter(r,filter,res,&mix_filter[layer],1);
        l=l*(int32_t)vol/127;
        r=stereo?r*(int32_t)vol/127:l;
        if ((effects || fx->phase_active) && (l || r || fx->phase_active || (groove_enabled & (1u<<layer))))
            qa_effects(fx,effects,&l,stereo?&r:0);
        if(!stereo)r=l;
        const SendGain send=slew_ready?sends[layer]:send_gain(layer,effects);
        const int32_t mono=stereo?(l+r)*181/256:l;
        if(!compact_fx)mix_room_send+=(int32_t)(((int64_t)mono*send.room)/32768);
        mix_delay_send+=(int32_t)(((int64_t)mono*send.delay)/32768);
    }
    if(pan>64){
        if(layer==5) r+=l*(int32_t)(pan-64)*181/(63*256);
        l=l*(127-(int32_t)pan)/63;
    }
    if(pan<64){
        if(layer==5) l+=r*(64-(int32_t)pan)*181/(64*256);
        r=r*(int32_t)pan/64;
    }
#ifdef MDMA_PANEL_LCD
    if (panel_meter_active) {
        const unsigned magnitude_l = (unsigned)(l < 0 ? -l : l);
        const unsigned magnitude_r = (unsigned)(r < 0 ? -r : r);
        const unsigned peak = magnitude_l > magnitude_r ? magnitude_l : magnitude_r;
        if (peak > meter_peaks[layer]) meter_peaks[layer] = peak;
    }
#endif
    *left += l;
    *right += r;
}

static int16_t qa_clip16(int32_t value)
{
    return (int16_t)(value>32767?32767:value< -32768?-32768:value);
}
/* Oversample only the nonlinear residual. Dry audio stays sample aligned. */
static inline __attribute__((always_inline)) int32_t sat_residual(int32_t x,unsigned drive)
{
    /* At full drive the input and table step have a common factor of
     * three. Reduce it before interpolation, preserving integer rounding. */
    if(drive==127){
        const unsigned mag=x<0?0u-(unsigned)x:(unsigned)x;
        const unsigned index=mag>>8;
        const int32_t curve=index>=128u?32767:mix_tanh[index]+
            (mix_tanh[index+1]-mix_tanh[index])*(int32_t)(mag&255u)/256;
        return (x<0?-curve:curve)-x;
    }
    int32_t driven=x+x*(int32_t)drive*2/127;
    unsigned mag=(unsigned)(driven<0?-driven:driven);
    unsigned index=mag/768u,rem=mag%768u;
    int32_t curve=index>=128u?32767:mix_tanh[index]+(mix_tanh[index+1]-mix_tanh[index])*(int32_t)rem/768;
    return (driven<0?-curve:curve)-x;
}
static inline __attribute__((always_inline)) void qa_effects(LayerEffects *fx, uint32_t effects, int32_t *left, int32_t *right)
{
    const unsigned phs=(effects>>16)&127u, sat=effects>>24;
    const bool compact=compact_fx;
    if(phs && phase_relief<8){
        if(!fx->phase_active){
            static const uint32_t initial[]={0,715827883u,2147483648u,2863311531u,1431655765u,3579139413u,1073741824u,3221225472u};
            fx->phase=initial[fx-layer_effects];
            fx->phase_count=0;
            fx->phase_active=true;
        }
        if(!(fx->phase_count++ & 15u)){
            fx->phase_coeff=mix_phaser[(unsigned)(32768+lead_sin(fx->phase))>>9];
            fx->phase+=1745256u;
        }
        int32_t *channels[]={left,right};
        for(unsigned c=0;c<(right?2u:1u);c++){
            int32_t x=*channels[c];
#ifdef __clang__
#pragma clang loop unroll(full)
#endif
            for(unsigned i=0;i<4u;i++){
                /* Keep both modes on the same LFO and delay states. */
                if(i==1 && compact)break;
                const int32_t y=fx->phase_state[c][i]+(int32_t)(((int64_t)x*fx->phase_coeff)>>15);
                fx->phase_state[c][i]=x-(int32_t)(((int64_t)y*fx->phase_coeff)>>15);
                x=y;
            }
            const int32_t delta=x-*channels[c];
            const int wet=phs==127?delta/2:delta*(int32_t)phs/254;
            *channels[c]+=phase_relief?wet*(8-(int)phase_relief)/8:wet;
        }
    } else if(fx->phase_active){
        memset(fx->phase_state,0,sizeof fx->phase_state);
        fx->phase_active=false;
    }
    if(sat){
        int32_t *channels[]={left,right};
        for(unsigned c=0;c<(right?2u:1u);c++){
            const int32_t x=*channels[c];
            const int32_t residual=sat_residual(x,sat);
            if(compact){
                *channels[c]+=sat==127?residual:residual*(int32_t)sat/127;
                fx->sat_input[c]=x;
                fx->sat_residual[c]=residual;
                continue;
            }
            /* Use the endpoint average when the second guard is active. */
            const int32_t mid=drum_stride>=2?(fx->sat_residual[c]+residual)/2:
                sat_residual((x+fx->sat_input[c])/2,sat);
            *channels[c]+=(fx->sat_residual[c]+2*mid+residual)*(int32_t)sat/508;
            fx->sat_input[c]=x;
            fx->sat_residual[c]=residual;
        }
    }else{
        fx->sat_input[0]=*left;if(right)fx->sat_input[1]=*right;
        fx->sat_residual[0]=fx->sat_residual[1]=0;
    }
}
