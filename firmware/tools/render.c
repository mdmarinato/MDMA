/* SPDX-License-Identifier: GPL-3.0-only */
/* Standalone offline instrument. Instantiate a fresh module per bounce.
 * Keep all six generators running so solo prints share RNG and timing. */
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
void *memset(void *p,int v,size_t n){uint8_t *a=p;while(n--)*a++=v;return p;}
void *memcpy(void *d,const void *s,size_t n){uint8_t *a=d;const uint8_t *b=s;while(n--)*a++=*b++;return d;}
int memcmp(const void *p,const void *q,size_t n){
    const uint8_t *a=p,*b=q;
    while(n--){int d=*a++-*b++;if(d)return d;}
    return 0;
}
#define FL_IN(a,n,lo,hi) ((a)>=(lo) && (a)<=(hi) && (n)<=(hi)-(a))
#define FL_GUARD(a,n) (FL_IN(a,n,0xB1000u,0xB3000u)||FL_IN(a,n,0xF4000u,0xFC000u))
#define LEAD_CUTOFF_LAST 32
#define LEAD_CUTOFF_DEFAULT 14
static int32_t lead_cutoff_position=14;
static void lead_cutoff_turn(int32_t delta){lead_cutoff_position+=delta;}
static const bool flash_ok=false;
static struct {uint32_t notes;} fm1_in;
#define st_read(...) (-1)
#define fl_write(...) (-1)
#define fl_erase4k(...) (-1)
#define draw_text_box(...) ((void)0)
enum { BTN_HOME,BTN_PLAY,BTN_FX,BTN_SEQ,BTN_EDIT,BTN_LFO,BTN_ENV,BTN_ARP };
static unsigned frame,block_start,nevents;
enum { MAX_EVENTS=8192 };
static uint32_t events[MAX_EVENTS][4],ends[MAX_EVENTS];
/* One-based indices for the monophonic Bass and Lead lanes. */
static unsigned gate[4];
static void track_gate(unsigned lane)
{
    gate[lane]=nevents;
    ends[nevents-1]=UINT32_MAX;
}
static void end_gate(unsigned lane)
{
    if(gate[lane])ends[gate[lane]-1]=frame;
    gate[lane]=0;
}
static void note_event(unsigned layer,unsigned pitch,unsigned velocity,unsigned offset)
{
    if(!pitch)return;
    if(nevents==MAX_EVENTS)__builtin_trap();
    uint32_t *event=events[nevents++];
    if(layer==3)track_gate(3);
    event[0]=frame+offset;event[1]=layer;event[2]=pitch;event[3]=velocity;
}
#define MDMA_RENDER
#include "mdma_groove.c"
static bool quiet(void){return true;}
#include "mdma_save_probe.c"

static uint8_t wire[GROOVE_RECORD];
static int32_t samples[512];
uint8_t *record_ptr(void){return wire;}
unsigned event_count(void){return nevents;}
uint32_t *events_ptr(void){return events[0];}
uint32_t *ends_ptr(void){return ends;}
unsigned start(unsigned mask,unsigned bars,unsigned stride)
{
    if(!mask || mask>63 || !bars || bars>16 || (stride!=1 && stride!=2 && stride!=4))return 0;
    panel_defaults();
    if(!project_load(wire,sizeof wire,true))return 0;
    groove_publish();panel_publish();
    listen_mask=mask;
    stage_enabled=studio[XY_PATH]!=0;
    groove_enabled=63;
    drum_rate(stride);
    return (661500u/groove_edits[active_city].bpm)*16*bars;
}
int32_t *render(void)
{
    memset(samples,0,sizeof samples);
    groove_audio(samples,256,false);
    block_start+=256;
    return samples;
}
