typedef struct {
    VoiceFilter first,second,hp;
    uint32_t start_inc,goal_inc,glide_age,glide_len,env_age,env_len;
    int32_t pitch_log,cut_log,cut_delta;
    unsigned base,top,res100,attack,gate_len,gain,target_gain,release;
    bool held;
} Acid;
static Acid acid;
static int bass_body;
static void acid_note(unsigned inc,unsigned base,unsigned top,unsigned decay,unsigned res,bool fresh,
                      unsigned glide,unsigned attack,unsigned level,unsigned duration,unsigned velocity)
{
#ifdef MDMA_RENDER
    note_event(1,inc,velocity?velocity:(fresh?112:82),0);
#endif
    if(!manual_bass_inc)mod_trigger(1,velocity?velocity:100);
    if(fresh || inc!=acid.goal_inc){
        acid.start_inc=fresh&&acid.held?inc*2u:(bass_inc?bass_inc:inc);
        acid.goal_inc=inc;acid.glide_age=0;acid.glide_len=glide/4;
        acid.pitch_log=voice_log(inc)-voice_log(acid.start_inc);
    }
    acid.base=base;acid.top=top;acid.cut_log=voice_log(base)-voice_log(top);
    acid.env_age=0;acid.env_len=decay>750?decay:750;
    acid.res100=res;acid.gate_len=duration/4;
    /* A retrigger may arrive before the previous note has faded. Continue
     * from its current level, including when the new accent is softer. */
    if(fresh){
        acid.attack=attack/4;
        acid.target_gain=level;
        if(!acid.attack)acid.gain=level;
    }
    acid.release=acid.held?882:331;
}
static unsigned acid_tick,duck_left,synth_duck_left;
static unsigned bass_duck,synth_duck;
/* The kick is scheduled ~3 ms ahead. Ease into ducking over that attack
 * instead of cutting a sustained waveform at an arbitrary phase. */
static unsigned duck_attack(unsigned current,unsigned target)
{
    if(studio[DUCK_ATTACK] && target>current)
        return current+1+(target-current)/(1u+studio[DUCK_ATTACK]*2u);
    return target>current ? current+((target-current+7u)>>3) : target;
}
static unsigned duck_reduction(unsigned remaining,unsigned nominal,unsigned depth)
{
    const unsigned release=studio[DUCK_RELEASE]*256u;
    const unsigned span=release?release:nominal;
    if(remaining>span)remaining=span;
    if(studio[DUCK_DEPTH])depth=studio[DUCK_DEPTH]*250;
    if(studio[DUCK_CURVE])remaining-=(remaining-remaining*remaining/span)*studio[DUCK_CURVE]/127;
    return remaining*depth/span;
}
static int32_t acid_render(bool enabled)
{
    if(!enabled && !acid.gain)return 0;
    if(!enabled){acid.held=false;acid.gate_len=0;acid.attack=0;}
    if(acid.attack && enabled){
        int32_t delta=(int32_t)acid.target_gain-(int32_t)acid.gain;
        acid.gain=(unsigned)((int32_t)acid.gain+delta/(int32_t)acid.attack);
        --acid.attack;
    }else if(!(enabled&&acid.held)&&!acid.gate_len){
        unsigned loss=acid.gain/(acid.release?acid.release:1323);
        acid.gain=acid.gain>loss+1?acid.gain-loss-1:0;
    }
    if(acid.gate_len)--acid.gate_len;
    if(!acid.gain)return 0;
    if(acid.glide_age<acid.glide_len){
        unsigned u=acid.glide_age++*65536u/acid.glide_len;
        bass_inc=voice_scale(acid.start_inc,voice_exp((int32_t)((int64_t)acid.pitch_log*u>>16)));
    }else bass_inc=acid.goal_inc;
    unsigned age=acid.env_age>>8;
    static unsigned last_model,opening;
    const unsigned model=studio[BASS_MODEL];
    if(!(acid_tick++&7u) || model!=last_model){
        last_model=model;
        int32_t cut=acid.base;
        if(age<529)cut+=(int32_t)(acid.top-acid.base)*(int32_t)age/529;
        else if(age<acid.env_len){
            unsigned u=(age-529)*65536u/(acid.env_len-529);
            cut=(int32_t)voice_scale(acid.top,voice_exp((int32_t)((int64_t)acid.cut_log*u>>16)));
        }
        const unsigned mode=voice_mode[1];
        int32_t delta=(int32_t)((int64_t)(cut-(int32_t)acid.base)*voice_gain[1][2]>>16);
        cut=(int32_t)acid.base+((mode&4)?-3*delta/4:delta);
        cut=(int32_t)voice_scale(cut<20?20u:(unsigned)cut,voice_gain[1][0]);
        if(model){
            /* The alternate filters also follow the note envelope. Only
             * compute coefficients for the model that will actually run. */
            opening=cut>2048?32u:(unsigned)cut>>6;
        }else{
            cut*=4;
            const unsigned q=voice_inv_q(acid.res100,voice_gain[1][1],mode&2,mode&1);
            voice_filter_set(&acid.first,(mode&1)?2:0,(unsigned)cut,q);
            if(mode&1)voice_filter_set(&acid.second,0,(unsigned)cut,voice_inv_q(acid.res100,voice_gain[1][1],mode&2,false));
            else {
                /* Matched low-pass stages share coefficients, never history. */
                acid.second.a1=acid.first.a1;acid.second.a2=acid.first.a2;
                acid.second.b0=acid.first.b0;acid.second.b1=acid.first.b1;acid.second.b2=acid.first.b2;
            }
        }
        if(!acid.hp.b0)voice_filter_set(&acid.hp,1,filter_at_rate(110,MIX_DIV),32768);
    }
    if(age<acid.env_len)acid.env_age+=((voice_mode[1]&8)?110729624u:67108864u)/voice_gain[1][3];
    const unsigned pitch=mod_pitch(1,bass_inc);
    const unsigned lo=pitch-voice_scale(pitch,227),hi=pitch+voice_scale(pitch,228);
    bass_phase+=4u*lo;bass_phase2+=4u*hi;bass_sub_phase+=4u*pitch;
    int32_t x=(lead_saw(bass_phase,4u*lo)+lead_saw(bass_phase2,4u*hi))*32/100;
    if(model==1){
        static MixFilter state;
        x=qa_filter(x,12+(opening>>1)+((heard_mix[1]>>16)&127)/4,(heard_mix[1]>>24)&127,&state,0);
    }else if(model==2){
        static int32_t pole[4];
        int cutoff=25+(int)opening+(int)(heard_mix[1]>>16&127);
        int feedback=(int)(heard_mix[1]>>24&127);
        x=signed_tanh(x-pole[3]*feedback/48);
        for(unsigned i=0;i<4;i++){
            pole[i]+=(x-pole[i])*cutoff/256;
            x=pole[i];
        }
    }else x=voice_filter(&acid.second,voice_filter(&acid.first,x));
    x=signed_tanh(qa_clip16(x)*11/10)*32768/26231;
    /* Bring the fundamental forward while pulling the resonant pair back.
     * The dry path preserves the original integer rounding. */
    x=voice_filter(&acid.hp,x);
    int32_t fundamental=lead_sin(bass_sub_phase);
    if(bass_body)x=(x*(256-bass_body)+fundamental*(72+bass_body))/256;
    else x+=fundamental*9/32;
    unsigned gain=acid.gain>>9;
    if(bass_duck)gain=gain*(32768u-duck_reduction(bass_duck,9702,23593))>>15;
    return (int32_t)(((int64_t)x*gain*city_timbres[voice_bank[1]].acidLvl)>>31);
}
