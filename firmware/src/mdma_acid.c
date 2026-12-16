typedef struct {
    VoiceFilter first,second,hp;
    uint32_t start_inc,goal_inc,glide_age,glide_len,env_age,env_len;
    int32_t pitch_log,cut_log,cut_delta;
    unsigned base,top,res100,attack,gate_len,gain,target_gain,release;
    bool held;
} Acid;
static Acid acid;
static void acid_note(unsigned inc,unsigned base,unsigned top,unsigned decay,unsigned res,bool fresh,
                      unsigned glide,unsigned attack,unsigned level,unsigned duration)
{
    if(fresh || inc!=acid.goal_inc){
        acid.start_inc=fresh&&acid.held?inc*2u:(bass_inc?bass_inc:inc);
        acid.goal_inc=inc;acid.glide_age=0;acid.glide_len=glide/4;
        acid.pitch_log=voice_log(inc)-voice_log(acid.start_inc);
    }
    acid.base=base;acid.top=top;acid.cut_log=voice_log(base)-voice_log(top);
    acid.env_age=0;acid.env_len=decay>750?decay:750;
    acid.res100=res;acid.gate_len=duration/4;
    if(fresh){acid.gain=0;acid.attack=attack/4;acid.target_gain=level;}
    acid.release=acid.held?882:331;
}
static unsigned acid_tick,duck_left,synth_duck_left;
static int32_t acid_render(bool enabled)
{
    if(!enabled && !acid.gain)return 0;
    if(!enabled){acid.held=false;acid.gate_len=0;acid.attack=0;}
    if(acid.attack && enabled){
        acid.gain+=(acid.target_gain-acid.gain)/acid.attack;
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
    if(!(acid_tick++&7u)){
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
        cut*=4;
        const unsigned q=voice_inv_q(acid.res100,voice_gain[1][1],mode&2,mode&1);
        voice_filter_set(&acid.first,(mode&1)?2:0,(unsigned)cut,q);
        voice_filter_set(&acid.second,0,(unsigned)cut,voice_inv_q(acid.res100,voice_gain[1][1],mode&2,false));
        if(!acid.hp.b0)voice_filter_set(&acid.hp,1,440,32768);
    }
    if(age<acid.env_len)acid.env_age+=((voice_mode[1]&8)?110729624u:67108864u)/voice_gain[1][3];
    const unsigned lo=bass_inc-voice_scale(bass_inc,227),hi=bass_inc+voice_scale(bass_inc,228);
    bass_phase+=4u*lo;bass_phase2+=4u*hi;bass_sub_phase+=4u*bass_inc;
    int32_t x=(lead_saw(bass_phase,4u*lo)+lead_saw(bass_phase2,4u*hi))*32/100;
    x=voice_filter(&acid.second,voice_filter(&acid.first,x));
    x=signed_tanh(qa_clip16(x)*11/10)*32768/26231;
    x=voice_filter(&acid.hp,x)+lead_sin(bass_sub_phase)*3/10;
    unsigned gain=acid.gain>>9;
    if(duck_left)gain=gain*(32768u-duck_left*25559u/9702u)>>15;
    return (int32_t)(((int64_t)x*gain*city_timbres[voice_bank[1]].acidLvl)>>31);
}
