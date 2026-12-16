/* Stereo Freeverb topology and dotted-eighth return at the FM-1 sample rate. */
static int16_t delay_line[33077] __attribute__((section(".pool")));
enum { ROOM_SAMPLES=1116+1188+1277+1356+1422+1491+1557+1617+556+441+341+225 };
static int16_t room_lines[2*ROOM_SAMPLES+12*23] __attribute__((section(".pool")));
static unsigned room_index[2][12], delay_index;
static int32_t room_damp[2][8];
static VoiceFilter return_lp[2];
static volatile bool audio_lite;
static int32_t room_gain=32768;
static int32_t comp_envelope[3];
static int32_t comp_gain(unsigned kind,int32_t l,int32_t r)
{
    static const int32_t attack[]={19304090,47605579,93110628}, release[]={778850,1216699,1946051};
    static const int32_t *const table[]={mix_comp0,mix_comp1,mix_comp2};
    int32_t pk=l<0?-l:l, rp=r<0?-r:r;
    if(rp>pk) pk=rp;
    int32_t delta=pk*256-comp_envelope[kind];
    comp_envelope[kind]+=(int32_t)(((int64_t)delta*(delta>0?attack[kind]:release[kind]))>>30);
    unsigned x=(unsigned)comp_envelope[kind]>>8, i=x>>7;
    if(i>=1024)return table[kind][1024];
    return table[kind][i]+((table[kind][i+1]-table[kind][i])*(int32_t)(x&127)>>7);
}
static int32_t room_run(unsigned ch,int32_t input)
{
    static const uint16_t lengths[]={1116,1188,1277,1356,1422,1491,1557,1617,556,441,341,225};
    unsigned offset=ch*ROOM_SAMPLES;
    int32_t sum=0;
    for(unsigned k=0;k<12;++k){
        unsigned idx=room_index[ch][k], n=(lengths[k]+ch*23+2)/4;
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
    static unsigned tail_frames;
    if(drums[0]||drums[1]||bass[0]||bass[1]||synth[0]||synth[1]||mix_room_send||mix_delay_send)
        tail_frames=3u*44100u;
    else if(tail_frames)--tail_frames;
    else return;
    static unsigned previous=~0u;
    const unsigned profile=city_pattern_bank(city);
    const CityTimbre *p=&city_timbres[profile];
    if(previous!=profile){
        voice_filter_set(&return_lp[0],0,8800,29205);
        voice_filter_set(&return_lp[1],0,(p->rvLp>>16)*4,29205);
        previous=profile;
    }
    unsigned rd=delay_index+33077u-delay_frames;
    if(rd>=33077u)rd-=33077u;
    const int32_t wet=voice_filter(&return_lp[0],delay_line[rd]);
    delay_line[delay_index]=qa_clip16(mix_delay_send+(int32_t)((int64_t)wet*p->dlFb>>16));
    if(++delay_index==33077u)delay_index=0;
    int32_t room_in=voice_filter(&return_lp[1],mix_room_send)*6/100;
    static unsigned dynamics_clock;
    static int32_t gains[3]={32768,32768,32768};
    const bool update=!(dynamics_clock++&1u);
    if(update)gains[0]=comp_gain(0,synth[0],synth[1]);
    int32_t dyn=gains[0];
    if(audio_lite && room_gain>0)room_gain-=64;
    if(!audio_lite && room_gain<32768)room_gain+=64;
    int32_t pair[2];
    for(unsigned c=0;c<2;++c){
        int32_t rv=room_gain?(int32_t)((int64_t)room_run(c,room_in)*p->rvLvl*6>>16):0;
        if(room_gain<32768)rv=(int32_t)((int64_t)rv*room_gain>>15);
        int32_t dry=drums[c]+(bass[c]+(int32_t)((int64_t)wet*p->dlLvl>>16)+rv+(int32_t)((int64_t)synth[c]*dyn/40960))*7/10;
        /* DC blocker with a 27 Hz corner at 44.1 kHz. */
        static int32_t dc[2];
        dc[c]+=(dry*256-dc[c])>>6;
        pair[c]=dry-(dc[c]>>8);
    }
    for(unsigned k=1;k<=2;++k){
        if(update)gains[k]=comp_gain(k,pair[0],pair[1]);
        dyn=gains[k];
        for(unsigned c=0;c<2;++c)pair[c]=(int32_t)((int64_t)pair[c]*dyn>>15);
    }
    for(unsigned c=0;c<2;++c){
        int32_t x=(int32_t)((int64_t)pair[c]*p->master>>16);
        out[c]+=x;
    }
}
