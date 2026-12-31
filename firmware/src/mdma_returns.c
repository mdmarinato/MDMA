/* Stereo Freeverb topology and dotted-eighth return at the FM-1 sample rate. */
/* The longest dotted eighth is 3/4 second at 11,025 Hz. */
enum { DELAY_CAP=MIX_HZ*3/4+1 };
static int16_t delay_line[DELAY_CAP] __attribute__((section(".pool")));
/* Each comb and diffuser runs at 11.025 kHz. Round the taps individually
 * and pack both banks without allocating four times the delay memory. */
enum { ROOM_SAMPLES=3217 }; /* Sum of the longer right-channel taps. */
static int16_t room_lines[2*ROOM_SAMPLES] __attribute__((section(".pool")));
static unsigned room_index[2][12], delay_index, tail_frames;
static int32_t room_damp[2][8];
static VoiceFilter return_lp[2];
static int32_t room_gain=32768;
static unsigned room_clear,room_model;
static unsigned delay_tap,delay_goal,delay_fade;
static int32_t delay_read(unsigned frames)
{
    unsigned rd=delay_index+DELAY_CAP-frames;
    return delay_line[rd>=DELAY_CAP?rd-DELAY_CAP:rd];
}
/* Leave repeats in place on tempo changes. Finish a short crossfade
 * before accepting another target so rapid turns cannot jump the tap. */
static int32_t delay_sample(unsigned frames)
{
    if(frames>=DELAY_CAP)frames=DELAY_CAP-1;
    if(!delay_tap)delay_tap=frames;
    if(!delay_fade && frames!=delay_tap){
        delay_goal=frames;
        delay_fade=128;
    }
    int32_t sample=delay_read(delay_tap);
    if(delay_fade){
        sample+=(delay_read(delay_goal)-sample)*(int32_t)(128-delay_fade)/128;
        if(!--delay_fade)delay_tap=delay_goal;
    }
    return sample;
}
static int32_t comp_envelope[3];
static int32_t comp_gain(unsigned kind,int32_t l,int32_t r,bool reduced)
{
    static const int32_t attack[]={19304090,47605579,93110628}, release[]={778850,1216699,1946051};
    /* At half the update rate use 1 - (1 - coefficient)^2. */
    static const int32_t slow_attack[]={38261125,93100510,178147072};
    static const int32_t slow_release[]={1557135,2432019,3888575};
#ifdef MDMA_PACKED_MIX_LAB
    static const uint16_t *const table[]={mix_comp0_packed,mix_comp1_packed,mix_comp2_packed};
    static const unsigned high[]={MIX_COMP0_HIGH,MIX_COMP1_HIGH,MIX_COMP2_HIGH};
#else
    static const int32_t *const table[]={mix_comp0,mix_comp1,mix_comp2};
#endif
    int32_t pk=l<0?-l:l, rp=r<0?-r:r;
    if(rp>pk) pk=rp;
    int32_t delta=pk*256-comp_envelope[kind];
    int32_t coefficient=reduced?(delta>0?slow_attack[kind]:slow_release[kind]):
                                (delta>0?attack[kind]:release[kind]);
    comp_envelope[kind]+=(int32_t)(((int64_t)delta*coefficient)>>30);
    unsigned x=(unsigned)comp_envelope[kind]>>8, i=x>>7;
#ifdef MDMA_PACKED_MIX_LAB
    if(i>=1024)return table[kind][1024]+(1024u<high[kind]?65536:0);
    int32_t a=table[kind][i]+(i<high[kind]?65536:0);
    int32_t b=table[kind][i+1]+(i+1<high[kind]?65536:0);
    return a+((b-a)*(int32_t)(x&127)>>7);
#else
    if(i>=1024)return table[kind][1024];
    return table[kind][i]+((table[kind][i+1]-table[kind][i])*(int32_t)(x&127)>>7);
#endif
}
/* Four decorrelated delays with an orthogonal Hadamard feedback mix. */
static int16_t fdn_line[4][443] __attribute__((section(".pool")));
static int32_t fdn_run(unsigned ch,int32_t input)
{
    static const unsigned length[]={307,349,397,443};
    static unsigned at[4];
    static int32_t right;
    if(ch)return right;
    int32_t a=fdn_line[0][at[0]],b=fdn_line[1][at[1]],c=fdn_line[2][at[2]],d=fdn_line[3][at[3]];
    int32_t h[]={a+b+c+d,a-b+c-d,a+b-c-d,a-b-c+d};
    for(unsigned i=0;i<4;i++){
        fdn_line[i][at[i]]=qa_clip16(input+h[i]*39/100);
        if(++at[i]==length[i])at[i]=0;
    }
    right=b+d;
    return a-c;
}
static int32_t room_run(unsigned ch,int32_t input)
{
    if(room_model)return fdn_run(ch,input);
    static const uint16_t lengths[2][12]={
        {279,297,319,339,356,373,389,404,139,110,85,56},
        {285,303,325,345,361,379,395,410,145,116,91,62}
    };
    unsigned offset=ch*ROOM_SAMPLES;
    int32_t sum=0;
#ifdef __clang__
#pragma clang loop unroll(full)
#endif
    for(unsigned k=0;k<12;++k){
        unsigned idx=room_index[ch][k], n=lengths[ch][k];
        int16_t *cell=&room_lines[offset+idx];
        int32_t y=*cell;
        if(k<8){
            int32_t f=(3*y+room_damp[ch][k])/4;
            room_damp[ch][k]=f;
            *cell=qa_clip16(input+f*89/100);
            sum+=y;
        }else{
            *cell=qa_clip16(sum+y/2);
            sum=y-sum;
        }
        room_index[ch][k]=idx+1==n?0:idx+1;
        offset+=n;
    }
    return sum;
}
static int32_t signed_tanh(int32_t x)
{
    const unsigned mag=(unsigned)(x<0?-x:x), i=mag/768u;
    const int32_t v=i>=128?32767:mix_tanh[i]+(mix_tanh[i+1]-mix_tanh[i])*(int32_t)(mag%768)/768;
    return x<0?-v:v;
}
static void master_mix(unsigned city,unsigned delay_frames,int32_t drums[2],int32_t bass[2],int32_t synth[2],int32_t *out)
{
    /* An empty network has no output. Skip it from boot and after the taps have decayed. */
    if(drums[0]||drums[1]||bass[0]||bass[1]||synth[0]||synth[1]||mix_room_send||mix_delay_send)
        tail_frames=12u*MIX_HZ; /* mixer ticks, including late repeats */
    else if(tail_frames)--tail_frames;
    else return;
    static unsigned previous=~0u;
    const unsigned profile=city_pattern_bank(city);
    const CityTimbre *p=&city_timbres[profile];
    if(previous!=profile){
        voice_filter_set(&return_lp[0],0,filter_at_rate(2200,MIX_DIV),29205);
        voice_filter_set(&return_lp[1],0,filter_at_rate(p->rvLp>>16,MIX_DIV),29205);
        previous=profile;
    }
    const int32_t wet=voice_filter(&return_lp[0],delay_sample(delay_frames));
    delay_line[delay_index]=qa_clip16(mix_delay_send+(int32_t)((int64_t)wet*p->dlFb>>16));
    if(++delay_index==DELAY_CAP)delay_index=0;
    int32_t room_in=room_gain || !audio_lite ? voice_filter(&return_lp[1],mix_room_send)*6/100 : 0;
    static unsigned dynamics_clock;
    static int32_t gains[3]={32768,32768,32768};
    const bool reduced=compact_fx;
    const bool update=!(dynamics_clock++&(reduced?3u:1u));
    if(update)gains[0]=comp_gain(0,synth[0],synth[1],reduced);
    int32_t dyn=gains[0];
    /* Once muted, retire old echoes gradually. A full memset of the delay
     * bank in one audio interrupt would consume the remaining budget. */
    const unsigned requested=studio[REVERB_MODEL];
    if((audio_lite || requested!=room_model) && room_gain>0){
        /* Retire the room within half a DAC block under load. */
        room_gain=room_gain>1024?room_gain-1024:0;
        if(!room_gain){
            room_clear=2*ROOM_SAMPLES;
            memset(room_damp,0,sizeof room_damp);
            return_lp[1].z1=return_lp[1].z2=0;
        }
    }
    if(room_clear){
        /* Retire a few cells per tick. Never re-open an uncleared room. */
        unsigned count=audio_lite?1:12;
        do{
            room_lines[--room_clear]=0;
            if(room_clear<4*443)fdn_line[room_clear/443][room_clear%443]=0;
        }while(room_clear && --count);
    }
    if(!room_gain && !room_clear)room_model=requested;
    if(!audio_lite && !room_clear && room_model==requested && room_gain<32768)room_gain+=64;
    const int32_t delay_return=(int32_t)((int64_t)wet*p->dlLvl>>16);
    int32_t pair[2];
#ifdef __clang__
#pragma clang loop unroll(full)
#endif
    for(unsigned c=0;c<2;++c){
        int32_t rv=room_gain?(int32_t)((int64_t)room_run(c,room_in)*p->rvLvl*6>>16):0;
        if(room_gain<32768)rv=(int32_t)((int64_t)rv*room_gain>>15);
        /* Divide the signed Q15 product by 8192 then 5, rounding toward
         * zero as before. Avoid the 64-bit division helper per channel. */
        int32_t pad=(int32_t)(((int64_t)synth[c]*dyn)/8192)/5;
        int32_t dry=drums[c]+(bass[c]+delay_return+rv+pad)*7/10;
        /* DC blocker with a 27 Hz corner at 11.025 kHz. */
        static int32_t dc[2];
        dc[c]+=(dry*256-dc[c])>>6;
        pair[c]=dry-(dc[c]>>8);
    }
    for(unsigned k=1;k<=2;++k){
        if(update)gains[k]=comp_gain(k,pair[0],pair[1],reduced);
        dyn=gains[k];
        for(unsigned c=0;c<2;++c)pair[c]=(int32_t)((int64_t)pair[c]*dyn>>15);
    }
    for(unsigned c=0;c<2;++c){
        int32_t x=(int32_t)((int64_t)pair[c]*p->master>>16);
        out[c]+=x;
    }
}
