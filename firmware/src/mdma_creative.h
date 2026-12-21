/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include <stdint.h>
#include "mdma_sample.h"
#include "mdma_lorenz.h"

/* One RAM clip shared by Radio and UDP. Capture replaces the old take.
 * LIVE bypasses the clip without discarding it. */
enum { CREATIVE_LIVE, CREATIVE_CAPTURE, CREATIVE_LOOP, CREATIVE_GRAIN, CREATIVE_LORENZ, CREATIVE_CLEAR, CREATIVE_CANCEL };
enum { CREATIVE_MIX, CREATIVE_POSITION, CREATIVE_SIZE, CREATIVE_TONE,
       CREATIVE_START, CREATIVE_LENGTH, CREATIVE_REVERSE, CREATIVE_PITCH,
       CREATIVE_SPEED, CREATIVE_SCAN, CREATIVE_BEND, CREATIVE_PAN, CREATIVE_KNOBS };
#define CLIP_DEFAULTS {127,0,64,127,0,127,0,12,50,90,20,65}
static inline int creative_playing(unsigned mode){return mode>=CREATIVE_LOOP && mode<=CREATIVE_LORENZ;}
static inline unsigned creative_limit(unsigned k)
{
    return k==CREATIVE_REVERSE?1:k==CREATIVE_PITCH?24:127;
}
#if MDMA_NETWORK || defined(MDMA_CREATIVE_IMPLEMENTATION)
int creative_action(unsigned action);
int creative_capture_bar(unsigned bpm,int wait);
int creative_bar(void);
int creative_bar_waiting(void);
int creative_source_lost(void);
int creative_midi_chop(unsigned note,unsigned velocity);
unsigned creative_state(void);
int creative_ready(void);
void creative_wave(unsigned column,unsigned columns,int *low,int *high);
unsigned creative_wave_revision(void);
unsigned creative_get(unsigned knob);
void creative_set(unsigned knob,unsigned value);
#else
/* The offline panel harness has no radio source or audio ISR. */
static unsigned creative_preview[CREATIVE_KNOBS]=CLIP_DEFAULTS;
#ifdef MDMA_CREATIVE_UI_TEST
static bool creative_mock_ready,creative_mock_bar;
static unsigned creative_mock_state;
static inline int creative_action(unsigned action)
{
    if(action==CREATIVE_LIVE || action==CREATIVE_CLEAR){
        if(action==CREATIVE_CLEAR)creative_mock_ready=creative_mock_bar=false;
        creative_mock_state=CREATIVE_LIVE;
        return 1;
    }
    if(creative_mock_ready && creative_playing(action)){
        creative_mock_state=action;
        return 1;
    }
    return 0;
}
#else
static inline int creative_action(unsigned action){return action==CREATIVE_LIVE || action==CREATIVE_CLEAR;}
#endif
static inline int creative_capture_bar(unsigned bpm,int wait){(void)bpm;(void)wait;return 0;}
#ifdef MDMA_CREATIVE_UI_TEST
static inline int creative_bar(void){return creative_mock_bar;}
#else
static inline int creative_bar(void){return 0;}
#endif
static inline int creative_bar_waiting(void){return 0;}
static inline int creative_source_lost(void){return 0;}
static inline int creative_midi_chop(unsigned note,unsigned velocity){(void)note;(void)velocity;return 0;}
#ifdef MDMA_CREATIVE_UI_TEST
static inline unsigned creative_state(void){return creative_mock_state;}
static inline int creative_ready(void){return creative_mock_ready;}
static inline unsigned creative_wave_revision(void){return 1;}
#else
static inline unsigned creative_state(void){return CREATIVE_LIVE;}
static inline int creative_ready(void){return 0;}
static inline unsigned creative_wave_revision(void){return 0;}
#endif
static inline void creative_wave(unsigned column,unsigned columns,int *low,int *high)
{
    (void)column;(void)columns;*low=*high=0;
}
static inline unsigned creative_get(unsigned i){return i<CREATIVE_KNOBS?creative_preview[i]:0;}
static inline void creative_set(unsigned i,unsigned v){if(i<CREATIVE_KNOBS)creative_preview[i]=v>creative_limit(i)?creative_limit(i):v;}
#endif

#ifdef MDMA_CREATIVE_IMPLEMENTATION
enum { CLIP_LEN=4096, CLIP_FADE=64, BAR_CAPACITY=20480, BAR_FADE=64 };
/* One take is valid at a time. Overlay the unchanged short PCM with the
 * longer encoding instead of reserving both working buffers. */
static union {
    int16_t chop[CLIP_LEN];
    uint8_t loop[BAR_CAPACITY];
} clip_store __attribute__((aligned(4),section(".loop_audio")));
#define clip_pcm clip_store.chop
#define clip_bar_pcm clip_store.loop
static struct {
    unsigned frames,period,count,progress,offset,sub,index,inverse,follow;
    int total,at_a,at_b;
} bar;
static volatile unsigned bar_armed;
static volatile unsigned capture_pending;
static unsigned capture_frames, capture_follow, capture_period, capture_count;
static int capture_sum;
static volatile unsigned capture_lost;
static unsigned bar_start;
static unsigned chop_velocity,chop_note;
static volatile unsigned chop_active;

/* Independent companded samples: constant-time random waveform access and
 * no flash traffic. The original CHOP PCM and its render path are unchanged. */
static uint8_t bar_encode(int x)
{
    unsigned magnitude=x<0?-x:x;
    if(magnitude>32635)magnitude=32635;
    magnitude+=132;
    unsigned e=0;
    for(unsigned bits=magnitude>>7;bits>1;bits>>=1)++e;
    return (x<0?128:0)|(e<<4)|((magnitude>>(e+3))&15u);
}
static int bar_decode(uint8_t x)
{
    int v=(((x&15u)*8+132)<<((x>>4)&7))-132;
    return x&128u?-v:v;
}
int creative_bar(void){return bar.frames!=0;}
int creative_bar_waiting(void){return bar_armed!=0;}
int creative_source_lost(void){return capture_lost!=0;}

static void bar_rewind(void)
{
    bar.offset=bar.index=bar.sub=0;
    if(bar.count>1){
        bar.at_a=bar_decode(clip_bar_pcm[0]);
        bar.at_b=bar_decode(clip_bar_pcm[1]);
    }
}
static volatile unsigned clip_mode,clip_valid,clip_revision;
static volatile uint8_t clip_control[CREATIVE_KNOBS]=CLIP_DEFAULTS;
static struct {
    unsigned cursor,sub,half,shift,start[2],voice,ramp;
    int sum,a,b,tone[2],scan,pan,bend;
    unsigned base,length,reverse,rate,mod_count,trigger,gate,slice,pitch,level,sequenced;
    Lorenz orbit;
} clip;

void creative_wave(unsigned column,unsigned columns,int *low,int *high)
{
    *low=*high=0;
    if(!clip_valid || column>=columns)return;
    /* Read only completed capture data, on demand from the foreground. */
    const unsigned len=bar.frames?bar.count:CLIP_LEN;
    const unsigned begin=column*len/columns,end=(column+1)*len/columns;
    for(unsigned i=begin;i<end;i++){
        const int x=bar.frames?bar_decode(clip_bar_pcm[i]):clip_pcm[i];
        if(x<*low)*low=x;
        if(x>*high)*high=x;
    }
}

unsigned creative_wave_revision(void){return clip_revision;}
unsigned creative_state(void){return capture_pending?CREATIVE_CAPTURE:clip_mode;}
int creative_ready(void){return clip_valid && !capture_pending;}
unsigned creative_get(unsigned i){return i<CREATIVE_KNOBS?clip_control[i]:0;}
void creative_set(unsigned i,unsigned v){if(i<CREATIVE_KNOBS)clip_control[i]=v>creative_limit(i)?creative_limit(i):v;}

/* One sixteenth note is longer than a 256-frame block at every supported
 * tempo. Groove and the network mixer run in order on the same audio ISR. */
static struct { unsigned at,hit,slice,pitch,level; } event;

void creative_transport(int running)
{
    event.at=0;
    if(!running){
        clip.gate=0;sample_pattern.playhead=16;
        if(bar_armed){bar_armed=capture_pending=bar_start=0;}
    }
}

void creative_step(unsigned frame,unsigned step,unsigned city,unsigned scene,uint16_t kick,uint16_t accents)
{
    if(!step && (bar_armed || bar.follow))bar_start=frame+1;
    unsigned mode=sample_pattern.mode;
    if(bar.frames || chop_active || !mode || step>=16)return;
    unsigned turn=sample_pattern.variation&7u;
    unsigned mask=kick;
    if(turn&4u)mask|=accents;
    mask=((mask<<turn)|(mask>>(16-turn)))&65535u;
    sample_pattern.derived=mask;
    sample_pattern.playhead=step;
    event.at=frame+1;
    event.hit=((mode==SAMPLE_USER?sample_pattern.hits:mask)>>step)&1;
    unsigned seed=city*13u+scene*7u+step*5u+turn;
    event.slice=mode==SAMPLE_USER?sample_pattern.slice[step]:(seed&15u);
    event.pitch=mode==SAMPLE_USER?sample_pattern.pitch[step]:12u+((seed>>2)%3)*5;
    event.level=mode==SAMPLE_USER?sample_pattern.level[step]:((accents>>step)&1?127:98);
}

static void clip_restart(void)
{
    clip.cursor=clip.sub=clip.half=clip.voice=clip.ramp=0;
    clip.a=clip.b=0;
    clip.trigger=1;
}

static int creative_apply(unsigned action,unsigned bar_frames,int wait)
{
    uint32_t mask=plat_lock();
    if(action==CREATIVE_CANCEL){
        if(capture_pending){capture_pending=bar_armed=bar_start=0;}
        else if(clip_mode==CREATIVE_CAPTURE){
            clip_mode=CREATIVE_LIVE;
            bar.frames=bar.follow=0;
        }
        plat_unlock(mask);
        return 1;
    }
    if(action>CREATIVE_CLEAR || (action==CREATIVE_CAPTURE && (!listening || !primed)) ||
       (creative_playing(action) && !clip_valid) ||
       (bar.frames && (action==CREATIVE_GRAIN || action==CREATIVE_LORENZ))){
        plat_unlock(mask);
        return 0;
    }
    if(action==CREATIVE_CAPTURE){
        capture_frames=bar_frames;
        capture_period=(bar_frames+BAR_CAPACITY-1)/BAR_CAPACITY;
        if(capture_period<4)capture_period=4;
        capture_count=0;
        capture_sum=0;
        capture_follow=bar_frames && wait;
        bar_armed=capture_follow;
        bar_start=capture_lost=0;
        capture_pending=1;
        plat_unlock(mask);
        return 1;
    }
    capture_pending=0;
    if(action==CREATIVE_CLEAR){
        clip_valid=0;
        bar.frames=bar.follow=bar.count=bar.progress=0;
    }
    bar_armed=bar_frames && wait;
    bar_start=chop_active=0;
    if(bar.frames)bar_rewind();
    clip_restart();
    /* New playback resets the attractor. Slices and retriggers keep its orbit. */
    clip.scan=clip.pan=clip.bend=clip.mod_count=0;
    clip.orbit=(Lorenz){512,512,20*512};
    clip.gate=clip.sum=0;
    event.at=0;
    clip_mode=action==CREATIVE_CLEAR?CREATIVE_LIVE:action;
    plat_unlock(mask);
    /* Once invalid, the ISR cannot touch the clip until the next capture. */
    if(action==CREATIVE_CLEAR)for(unsigned i=0;i<BAR_CAPACITY;i++)clip_bar_pcm[i]=0;
    return 1;
}
int creative_action(unsigned action){return creative_apply(action,0,0);}
int creative_capture_bar(unsigned bpm,int wait)
{
    if(bpm<60 || bpm>240)return 0;
    return creative_apply(CREATIVE_CAPTURE,(44100u*240u+bpm/2)/bpm,wait);
}

int creative_midi_chop(unsigned note,unsigned velocity)
{
    uint32_t mask=plat_lock();
    if(capture_pending || !clip_valid || bar.frames){plat_unlock(mask);return 0;}
    if(velocity){
        chop_note=note;
        chop_velocity=velocity;
        chop_active=1;
        clip_restart();
        clip.scan=clip.pan=clip.bend=clip.mod_count=0;
        clip.tone[0]=clip.tone[1]=0;
        clip_mode=CREATIVE_LOOP;
    }
    /* A one-shot completes on its own; Note Off is consumed on this lane. */
    plat_unlock(mask);
    return 1;
}

static inline int clip_read(unsigned i)
{
    return clip_pcm[clip.base+(clip.reverse?clip.length-1-i:i)];
}

/* Latch trim and rate once per block or onset. The last slice still has
 * room for the minimum grain and the seam. All edits are non-destructive. */
static void clip_region(unsigned sequenced)
{
    static const uint16_t rate[]={512,542,575,609,645,683,724,767,813,861,912,967,
        1024,1085,1149,1218,1290,1367,1448,1534,1625,1722,1825,1933,2048};
    unsigned base=clip_control[CREATIVE_START]*(CLIP_LEN-128)/127;
    unsigned length=128+clip_control[CREATIVE_LENGTH]*(CLIP_LEN-base-128)/127;
    unsigned reverse=clip_control[CREATIVE_REVERSE];
    int pitch=clip_control[CREATIVE_PITCH];
    if(chop_active)pitch+=(int)chop_note-60;
    if(sequenced){
        unsigned offset=((length-128)*(clip.slice&15u))>>4;
        base+=offset;length-=offset;
        pitch+=(int)clip.pitch-12;
    }
    clip.rate=rate[pitch<0?0:pitch>24?24:pitch];
    if(clip.base!=base || clip.length!=length || clip.reverse!=reverse || sequenced!=clip.sequenced){
        clip_restart();
        clip.base=base;clip.length=length;clip.reverse=reverse;
        clip.sequenced=sequenced;
    }
}

/* Generate one 11.025 kHz mono sample. Loop overlaps its head and tail
 * to mask the seam. Two staggered grains have complementary triangular
 * windows. A new position is latched only at the silent end of a window. */
static inline int clip_next(unsigned mode)
{
    if(mode==CREATIVE_LOOP){
        unsigned i=clip.cursor;
        int a=clip_read(i);
        if(chop_active){clip.cursor=i+1;return a;}
        if(i>=clip.length-CLIP_FADE){
            unsigned t=i-(clip.length-CLIP_FADE);
            a+=((clip_read(t)-a)*(int)t)>>6;
        }
        clip.cursor=i+1==clip.length?CLIP_FADE:i+1;
        return a;
    }
    if(!clip.cursor){
        unsigned shift=6+((clip_control[CREATIVE_SIZE]*5u)>>7);
        while((2u<<shift)>clip.length)--shift;
        int head=clip_control[CREATIVE_POSITION]+clip.scan;
        unsigned pos=(head<0?0:head>127?127:head)*(clip.length-(2u<<shift))/127u;
        if(!clip.half || clip.shift!=shift){
            clip.shift=shift;
            clip.half=1u<<shift;
            clip.start[0]=clip.start[1]=pos;
        }
        clip.voice^=1;
        clip.start[clip.voice]=pos;
    }
    unsigned i=clip.cursor;
    int a=clip_read(clip.start[clip.voice^1]+clip.half+i);
    int b=clip_read(clip.start[clip.voice]+i);
    clip.cursor=(i+1)&(clip.half-1);
    return a+(((b-a)*(int)i)>>clip.shift);
}

static inline void bar_process(unsigned mode,int *l,int *r,int wet)
{
    if(mode==CREATIVE_CAPTURE){
        if(bar_armed)return;
        bar.total+=*l+*r;
        ++bar.sub;
        if(++bar.progress==bar.frames || bar.sub==bar.period){
            if(bar.count<BAR_CAPACITY)
                clip_bar_pcm[bar.count++]=bar_encode(bar.total/(int)(2*bar.sub));
            bar.total=bar.sub=0;
            if(bar.progress==bar.frames){
                bar_rewind();
                ++clip_revision;
                clip_valid=1;
                clip_mode=CREATIVE_LOOP;
            }
        }
    }else if(mode==CREATIVE_LOOP){
        int a=bar.at_a+((bar.at_b-bar.at_a)*(int)(bar.sub*bar.inverse)>>12);
        unsigned edge=bar.frames-1-bar.offset;
        if(edge>bar.offset)edge=bar.offset;
        if(edge<BAR_FADE)wet=wet*(int)edge>>6;
        *l+=((a-*l)*wet)>>7;
        *r+=((a-*r)*wet)>>7;
        if(++bar.offset==bar.frames)bar_rewind();
        else if(++bar.sub==bar.period){
            bar.sub=0;
            bar.at_a=bar.at_b;
            if(++bar.index+1<bar.count)bar.at_b=bar_decode(clip_bar_pcm[bar.index+1]);
        }
    }
}

static inline void clip_process(unsigned mode,int *l,int *r,int wet,int tone)
{
    if(mode==CREATIVE_CAPTURE && capture_pending){
        if(bar_armed)return;
        /* Keep A and its playback state intact until B overwrites sample zero. */
        if(capture_count+1<capture_period){
            capture_sum+=*l+*r;
            ++capture_count;
            return;
        }
        capture_pending=clip_valid=chop_active=0;
        bar.frames=capture_frames;
        bar.follow=capture_follow;
        bar.period=capture_period;
        bar.inverse=(4096u+bar.period/2)/bar.period;
        bar.count=bar.progress=bar.total=0;
        bar_rewind();
        clip_restart();
        if(bar.frames){
            bar.sub=bar.progress=capture_count;
            bar.total=capture_sum;
        }else{
            clip.sub=capture_count;
            clip.sum=capture_sum;
        }
        sample_pattern.solo=0;
        sample_pattern.mode=SAMPLE_FREE;
        clip_mode=CREATIVE_CAPTURE;
    }
    if(bar.frames)bar_process(mode,l,r,wet);
    else if(mode==CREATIVE_CAPTURE){
        /* Average both channels and four adjacent input frames. */
        clip.sum+=*l+*r;
        if(++clip.sub==4){
            clip_pcm[clip.cursor++]=(int16_t)(clip.sum>>3);
            clip.sub=0;
            clip.sum=0;
            if(clip.cursor==CLIP_LEN){
                clip.cursor=0;
                ++clip_revision;
                clip_valid=1;
                clip_restart();
                clip_region(sample_pattern.mode);
                clip_mode=CREATIVE_LOOP;
            }
        }
    }else if(creative_playing(mode) && (!clip.sequenced || clip.gate)){
        if(mode==CREATIVE_LORENZ && !(clip.mod_count++&127u)){
            lorenz_advance(&clip.orbit,clip_control[CREATIVE_SPEED]);
            clip.scan=(clip.orbit.x*clip_control[CREATIVE_SCAN])>>14;
            clip.bend=(clip.orbit.y*clip_control[CREATIVE_BEND])>>12;
            clip.pan=((clip.orbit.z-24*512)*clip_control[CREATIVE_PAN])>>14;
            if(clip.pan>100)clip.pan=100;
            if(clip.pan< -100)clip.pan=-100;
        }
        if(clip.trigger || clip.sub>=4096){
            clip.trigger=0;
            clip.sub&=4095;
            if(chop_active && clip.cursor==clip.length){
                chop_active=0;clip_mode=CREATIVE_LIVE;return;
            }
            clip.a=clip.b;clip.b=clip_next(mode);
        }
        int x=clip.a+(((clip.b-clip.a)*(int)clip.sub)>>12);
        int inc=(int)clip.rate+clip.bend;
        clip.sub+=inc<256?256:inc;
        if(clip.sequenced)x=x*(int)clip.level/127;
        if(chop_active){
            unsigned left=clip.length-clip.cursor;
            if(left<32)wet=wet*(int)left>>5;
            wet=wet*(int)chop_velocity/127;
        }
        if(clip.ramp<128)wet=wet*(int)++clip.ramp>>7;
        int left=clip.pan>0?x*(128-clip.pan)>>7:x;
        int right=clip.pan<0?x*(128+clip.pan)>>7:x;
        *l+=((left-*l)*wet)>>7;
        *r+=((right-*r)*wet)>>7;
    }
    if(tone<128){
        clip.tone[0]+=((*l-clip.tone[0])*tone)>>7;
        clip.tone[1]+=((*r-clip.tone[1])*tone)>>7;
        *l=clip.tone[0];*r=clip.tone[1];
    }
}
#endif
