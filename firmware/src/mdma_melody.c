/* SPDX-License-Identifier: GPL-3.0-only */
/* Sequenced melodic voices. Included after the groove phase and waveform helpers. */
enum { GROOVE_DRUMS=1, GROOVE_BASS=2, GROOVE_PLUCK=4, GROOVE_LEAD=8,
       GROOVE_AMB=16, GROOVE_SPARKS=32, GROOVE_ALL=63 };

/* Repeated 16-step rows share flash storage. Keep the full reference
 * in the generator for tests. No unpacking into the audio pool at boot. */
typedef struct {
    const int8_t *pluck;
    const uint8_t *pluck_density, *pluck_spacing;
    const int8_t *lead;
    const uint8_t *sparks_pitch, *sparks_density, *sparks_pan;
} MelodyPattern;
#ifdef MDMA_PACKED_MELODY_LAB
#include "mdma_melody_packed.h"
static inline MelodyPattern melody_unpack(const uint8_t *p)
{
    return (MelodyPattern){
        (const int8_t *)melody_packed_row(p,0),melody_packed_row(p,1),melody_packed_row(p,2),
        (const int8_t *)melody_packed_row(p,3),melody_packed_row(p,4),melody_packed_row(p,5),melody_packed_row(p,6)};
}
#else
#include "mdma_melody_rows.h"
#endif

/* Walk the selected stable phrase forward and back. GRID samples the phrase on
 * beats; STABLE can follow every step. A high accent resolves after two steps. */
static int scene_lead_note(unsigned bank,unsigned scene,unsigned variation,unsigned position,bool grid)
{
#ifdef MDMA_PACKED_MELODY_LAB
    const int8_t *notes=(const int8_t *)melody_packed_row(melody_packed_patterns[bank][scene][variation],3);
#else
    const int8_t *notes=melody_patterns[bank][scene][variation].lead;
#endif
    unsigned clock=scene==0?position/2u:position;
    unsigned slot=clock&15u;
    if(grid || (lead_modes & (1u<<LEAD_EDIT_RATE))){
        unsigned shift=(unsigned)((81920-2*lead_edit_state[LEAD_EDIT_RATE])>>15);
        slot&=~((1u<<shift)-1u);
    }
    const bool reverse=(clock&16u)!=0;
    int note=-1;
    for(unsigned i=0;i<16 && note<0;++i){
        unsigned step=(slot+16u-i)&15u;
        note=notes[reverse?15u-step:step];
    }
    if(note<0)return -1;
    static const uint8_t degrees[]={0,1,1,2,2,3,4,4,5,5,6,6};
    unsigned degree=7u*((unsigned)note/12u)+degrees[note%12];
    if(degree>7)degree=7;
    if(degree>=6 && (position&3u)>=2u)degree-=2;
    return (int)degree;
}

static unsigned pluck_delay,hit_frame;
static struct {unsigned inc,len,vel,profile;} pending_pluck;

static void melody_step(unsigned scene, uint32_t patterns, uint32_t origins, unsigned step,
                        unsigned position, unsigned step_frames, unsigned enabled)
{
#ifdef MDMA_PACKED_MELODY_LAB
    const MelodyPattern pp=melody_unpack(melody_packed_patterns[city_pattern_bank(pattern_origin(origins,2))][scene][(patterns>>6)&7u]);
    const MelodyPattern sp=melody_unpack(melody_packed_patterns[city_pattern_bank(pattern_origin(origins,5))][scene][(patterns>>15)&7u]);
    const MelodyPattern *pluck=&pp,*sparks=&sp;
#else
    const MelodyPattern *pluck = &melody_patterns[city_pattern_bank(pattern_origin(origins, 2))][scene][(patterns >> 6) & 7u];

    const MelodyPattern *sparks = &melody_patterns[city_pattern_bank(pattern_origin(origins, 5))][scene][(patterns >> 15) & 7u];
#endif
    if (enabled & GROOVE_PLUCK) {
        const bool buzios = !pattern_origin(origins, 2) && !((patterns >> 6) & 7u);
        const int note = buzios ? city_buzios_pluck[position & 31u] : pluck->pluck[step];
        if (note >= 0) {
            const unsigned delay = buzios ? 0u : pluck->pluck_spacing[step] * step_frames / 5u;
            const unsigned pitch = buzios ? lead_scale_degree((unsigned)note, harmonic_controls)
                : groove_pitch(33u - 9u + (unsigned)note) + 9u;
            const unsigned density=pluck->pluck_density[step];
            unsigned anchor=0;
            while(anchor<16 && pluck->pluck[anchor]<0) ++anchor;
            const unsigned profile=voice_bank[2];
            if(buzios || melody_random()<(unsigned)city_timbres[profile].plDen*(55u+density*22u)/100u || step==anchor){
                pending_pluck.inc=groove_inc(pitch);
                pending_pluck.len=buzios?7938:6174+1985*density+melody_random()*5292u/65536u;
                pending_pluck.vel=buzios?(position%8u==5u?540:720):550+120*density;
                pending_pluck.profile=profile;
                pluck_delay=delay+1;
            }
        }
    }
    const unsigned profile=voice_bank[5];
    if((enabled&GROOVE_SPARKS) && sparks->sparks_density[step] &&
       melody_random()<sparks->sparks_density[step]*(unsigned)city_timbres[profile].spkDen/127u){
        const unsigned inc=voice_scale(groove_inc(lead_scale_degree(sparks->sparks_pitch[step],harmonic_controls)),23831);
        unsigned level=650;
        if(studio[PHRASE_MODE]>=4)
            level=(arrangements[profile].accents&(1u<<step))?740:480+scene*40;
        hit_start(true,inc,4410+melody_random()*13230u/65536u,level,sparks->sparks_pan[step],profile);
    }
}

static void melody_sample(unsigned enabled, int32_t *left, int32_t *right)
{
    if (!(enabled & GROOVE_PLUCK)) pluck_delay=0;
    if(pluck_delay && (pluck_delay=pluck_delay>4?pluck_delay-4:0)==0)
        hit_start(false,pending_pluck.inc,pending_pluck.len,pending_pluck.vel,64,pending_pluck.profile);
    ++hit_frame;
    int32_t pl=0,sl=0,sr=0;
#ifdef __clang__
#pragma clang loop unroll(full)
#endif
    for(unsigned i=0;i<8;++i) if(plucks[i].len) pl+=hit_sample(&plucks[i],false,hit_frame);
#ifdef __clang__
#pragma clang loop unroll(full)
#endif
    for(unsigned i=0;i<6;++i) if(sparks_pool[i].len){
        HitVoice *v=&sparks_pool[i];
        const int32_t x=hit_sample(v,true,hit_frame);
        sl+=x*v->pan_l>>15;
        sr+=x*v->pan_r>>15;
    }


    drone_active=0;
    int32_t amb=0;
    const unsigned base=groove_inc(21u+(harmonic_controls&15u));
    /* Skip inactive voices, including suspended harmonics once their
     * release is over. Preserve the phase order and the manual tail. */
    if((enabled&GROOVE_AMB) || drones[0].fade)amb=drone_run(0,enabled&GROOVE_AMB,base);
    if(((enabled&GROOVE_AMB) && !compact_fx) || drones[1].fade || drones[2].fade){
        amb+=drone_run(1,enabled&GROOVE_AMB,base);
        amb+=drone_run(2,enabled&GROOVE_AMB,base);
    }
    if(manual_amb_inc || drones[3].fade)
        amb+=drone_run(3,manual_amb_inc!=0,manual_amb_inc?manual_amb_inc:drones[3].pitch);

    /* Ease the pluck attack and pull the widest sparks toward center.
     * The stereo correction cancels when summed to mono. */
    static int32_t previous_pluck;
    int32_t pick=pl+(previous_pluck-pl)/8;
    previous_pluck=pl;
    if(studio[PLUCK_EDGE])pick=strip_color(2,pick,studio[PLUCK_EDGE]);
    if(pick)qa_layer(2,pick,pick,left,right);
    if(sl||sr){
        int32_t side=(sl-sr)/16;
        if(studio[SPARK_EDGE]){
            /* Brighten the mid component equally instead of tilting pan. */
            const int mid=(sl+sr)/2;
            int edge=strip_color(5,mid,studio[SPARK_EDGE])-mid;
            sl+=edge;sr+=edge;
        }
        qa_layer(5,sl-side,sr+side,left,right);
    }
    if(amb){
        if(!compact_fx && studio[AMB_WIDTH]){
            static int32_t decorrelate[31];
            static unsigned at;
            static int32_t centre;
            centre+=(decorrelate[at]-centre)>>4;
            int32_t side=(decorrelate[at]-centre)*(int)studio[AMB_WIDTH]/384;
            decorrelate[at]=amb;
            if(++at==31)at=0;
            qa_layer(4,amb-side,amb+side,left,right);
        }else qa_layer(4,amb,amb,left,right);
    }
}

static bool melody_sounding(void)
{
    return hit_count || drone_active || manual_amb_inc;
}
