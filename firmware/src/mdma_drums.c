/* Voices own their envelopes so overlapping claps, hats and percussion retain their tails. */
typedef struct {
    unsigned lane,fade,wait,age,len,stop,inc,target,phase;
    int32_t volume,amp_log,start_log,freq_log;
    unsigned transition,attack,release,gain,kind,q,send_r,send_d;
    unsigned control,amplitude,age_step;
    VoiceFilter filter;
} DrumVoice;
static DrumVoice drum_pool[36];
/* Transient performance state. A mute never edits the pattern or the save. */
static volatile unsigned drum_mutes;
static unsigned drum_source,drum_live;
static int32_t drum_previous,previous_room,previous_delay;
static unsigned drum_pending;
static int32_t drum_prior,room_prior,delay_prior;
static unsigned drum_filter_hz(unsigned hz){return filter_at_rate(hz,drum_stride);}
static bool drum_muted(unsigned lane){return (drum_mutes & (1u<<lane))!=0;}
static uint8_t active_drums[36];
static int32_t drum_send_r,drum_send_d;
typedef struct {
    unsigned remaining,frames,count,step,velocity,started;
    int tone,shape[4];
} DrumRoll;
static DrumRoll rolls[6];
static unsigned roll_clock,roll_due,rolling;
static bool roll_hit;
static int drum_tone,drum_shape[4]; /* signed tenths around the neutral setting */
static int32_t drum_drive(int32_t x,unsigned gain)
{
    static unsigned last_gain;
    static int32_t norm;
    if(last_gain!=gain){last_gain=gain;norm=signed_tanh((int32_t)gain);}
    return norm?(int32_t)((int64_t)signed_tanh((int32_t)((int64_t)x*gain>>15))*32768/norm):x;
}
static void drum_start(unsigned kind,unsigned f,unsigned end,unsigned q,unsigned ms,unsigned stop,
                       unsigned amp,unsigned delay,unsigned sweep,unsigned rev,unsigned echo)
{
    /* Reuse the previous strike on a roll. Never reserve future voices. */
    const unsigned lo=kind<3?0:24,hi=kind<3?24:36;
    unsigned j=lo;
    for(unsigned i=lo;i<hi;++i){
        if(!drum_pool[i].len){j=i;break;}
        if(drum_pool[i].age>drum_pool[j].age)j=i;
    }
    if(roll_hit){
        for(unsigned i=0;i<drum_live;i++){
            unsigned k=active_drums[i];
            if(drum_pool[k].lane==drum_source && drum_pool[k].kind==kind){j=k;break;}
        }
    }
    if(drum_tone){
        f=f*(100+drum_tone*4)/100;
        end=end*(100+drum_tone*4)/100;
    }
    DrumVoice *v=&drum_pool[j];
    if(!v->len)active_drums[drum_live++]=(uint8_t)j;
    const unsigned len=ms*441/10;
    *v=(DrumVoice){.lane=drum_source,.kind=kind,.inc=f*97392u,.target=end,.len=len,.stop=stop*441/10,.q=q,
        .volume=(int32_t)(amp*32768/1000),.wait=delay,.transition=sweep*441/10,
        .release=voice_exp(drum_shape[3]*65536/10),.attack=drum_shape[2]>0?(unsigned)drum_shape[2]*80:0,
        .gain=(unsigned)(100+8*drum_shape[0]),.send_r=rev,.send_d=echo};
    if(!v->volume)v->volume=1;
    v->amp_log=voice_log(33)-voice_log((unsigned)v->volume);
    v->start_log=voice_log(f);
    v->freq_log=end?voice_log(end)-v->start_log:0;
    if(kind<3)voice_filter_set(&v->filter,kind,drum_filter_hz(f),voice_inv_q(q,65536,false,kind==2));
}
static void drum_hit(unsigned lane,unsigned step,unsigned delay,unsigned velocity)
{
    if(drum_muted(lane))return;
#ifdef MDMA_RENDER
    note_event(0,lane+1,velocity*127u/1000u,delay);
#endif
    mod_trigger(0,velocity*127u/1000u);
    drum_source=lane;
    const bool kit=voice_bank[0]!=0;
    const unsigned root=groove_inc(9+(harmonic_controls&15))/97392;
    const unsigned k=root>=82?root/2:root;
    if(lane==studio[DUCK_SOURCE]){
        const unsigned target=studio[DUCK_TARGET];
        const unsigned release=studio[DUCK_RELEASE]*256u;
        duck_left=target==2||target==3?0:release?release:kit?9702:8820;
        synth_duck_left=target==1||target==3?0:release?release:11025;
    }
    switch(lane){
    case 0:
        drum_start(3,kit?190:125,k,0,kit?450:360,kit?460:380,kit?1100:950,delay,kit?350:300,0,0);
        if(!roll_hit)drum_start(kit?1:2,kit?2500:1800,0,70,kit?12:10,kit?32:30,kit?500:140,delay,0,0,0);

        break;
    case 1: case 2:{
        const bool open=lane==2||step==14;
        const unsigned hz=kit?7500:lane==2?6200:6500;
        unsigned ms=open?(kit||lane==1?200:260):40;
        drum_start(1,hz,0,70,ms,ms+20,(kit?280:lane==2?200:220)*velocity/1000,delay,0,open?10:0,0);
        if(lane==2 && !kit && !roll_hit)drum_start(2,10500,0,160,70,90,130*velocity/1000,delay,0,8,0);
        break;}
    case 3:
        if(roll_hit){
            drum_start(2,1450,0,90,80,90,550,delay,0,0,25);
            break;
        }
        for(unsigned i=0;i<3;++i) drum_start(2,1500,0,90,20,40,kit?500:360,delay+485*i,0,0,0);
        drum_start(2,1300,0,90,200,220,kit?450:300,delay+1323,0,0,25);
        break;
    case 4:{
        static const unsigned freq[]={190,250,320,215,380};
        unsigned n=step*37%5,f=kit?300+n*120:freq[n];
        drum_start(3,kit?f:f*13/10,f,0,kit?120:200,kit?130:220,kit?180:380,delay,35,15,25);
        if(roll_hit)break;
        drum_start(3,kit?f*159/100:f*247/100,kit?f*159/100:f*19/10,0,kit?120:70,kit?130:90,kit?180:100,delay,35,15,25);
        drum_start(2,kit?f*5:f*7,0,kit?1000:150,kit?70:35,kit?90:55,kit?500:200,delay,0,10,15);
        break;}
    case 5: drum_start(2,400,5000,kit?600:300,300,320,kit?400:280,delay,300,30,20);break;
    }
}
static void drum_roll_tick(void)
{
    if(!rolling || roll_clock++!=roll_due)return;
    roll_due=~0u;
    roll_hit=true;
    for(unsigned lane=0;lane<6;lane++){
        DrumRoll *r=rolls+lane;
        if(!r->remaining)continue;
        if(drum_muted(lane)){
            r->remaining=0;rolling&=~(1u<<lane);continue;
        }
        unsigned next=r->started+r->frames*(r->count-r->remaining)/r->count;
        if(next<roll_clock){
            memcpy(drum_shape,r->shape,sizeof drum_shape);
            drum_tone=r->tone;
            drum_hit(lane,r->step,0,r->velocity);
            if(!--r->remaining){rolling&=~(1u<<lane);continue;}
            next=r->started+r->frames*(r->count-r->remaining)/r->count;
        }
        if(next<roll_due)roll_due=next;
    }
    roll_hit=false;drum_tone=0;memset(drum_shape,0,sizeof drum_shape);
    if(!rolling)roll_clock=0;
}
/* Check existing voices once per audio block. New triggers check the mask at dispatch. */
static void drum_mute_tails(void)
{
    if(!drum_mutes)return;
    for(unsigned i=0;i<drum_live;i++){
        DrumVoice *v=&drum_pool[active_drums[i]];
        if(!drum_muted(v->lane) || v->fade)continue;
        if(v->wait){v->wait=0;v->stop=0;}
        else v->fade=64;
    }
}
/* Keep envelope and sweep calculations outside the per-voice sample loop. */
static __attribute__((noinline)) void drum_control(DrumVoice *v,unsigned age)
{
    unsigned u=age>=v->len?65536u:age*65536u/v->len;
    unsigned amp=voice_scale((unsigned)v->volume,voice_exp((int32_t)((int64_t)v->amp_log*u>>16)));
    v->amplitude=amp*v->gain/100;
    v->age_step=16777216u/voice_scale(voice_gain[0][1],v->release);
    unsigned hz;
    if(v->target){
        unsigned t=age>=v->transition?65536u:age*65536u/v->transition;
        hz=voice_exp(v->start_log-16*65536+(int32_t)((int64_t)v->freq_log*t>>16));
        if(v->kind<3)voice_filter_set(&v->filter,v->kind,drum_filter_hz(hz),voice_inv_q(v->q,65536,false,v->kind==2));
        else v->inc=hz*97392u;
    }
}

static int32_t drum_sample_run(bool batch)
{
    if(rolling)drum_roll_tick();
    /* Keep triggers and the output clock at 44.1 kHz. In dense mixes
     * interpolate between half-rate drum samples, including their sends. */
    if(batch && drum_pending){
        drum_pending=0;drum_send_r=previous_room;drum_send_d=previous_delay;
        return drum_previous;
    }
    if(drum_pending){
        if(!--drum_pending){
            drum_send_r=previous_room;drum_send_d=previous_delay;
            return drum_previous;
        }
        const int t=(int)drum_pending;
        drum_send_r=previous_room+(room_prior-previous_room)*t/4;
        drum_send_d=previous_delay+(delay_prior-previous_delay)*t/4;
        return drum_previous+(drum_prior-drum_previous)*t/4;
    }
    drum_pending=batch?0:drum_stride-1;
    drum_send_r=drum_send_d=0;
    if(!drum_live){drum_pending=0;previous_room=previous_delay=drum_previous=0;return 0;}
    const uint32_t edits=city_voice_edit[playing_city][0];
    const int punch=lead_edit_detent(edits,2);
    const unsigned window=(voice_mode[0]&4)?265:1102;
    int32_t sum=0;
    for(unsigned i=0;i<drum_live;){
        DrumVoice *v=&drum_pool[active_drums[i++]];
        if(v->wait){v->wait=v->wait>drum_stride?v->wait-drum_stride:0;continue;}
        unsigned age=v->age>>8;
        if(age>=v->stop){v->len=0;active_drums[--i]=active_drums[--drum_live];continue;}
        if(!(v->control++&15u)){
            drum_control(v,age);
        }
        int32_t wave;
        if(v->kind==3){v->phase+=mod_pitch(0,v->inc)*drum_stride;wave=lead_sin(v->phase);}
        else wave=voice_filter(&v->filter,(int32_t)melody_random()-32768);
        int32_t val=(int32_t)((int64_t)wave*v->amplitude>>15);
        if(punch && age<window){
            val+=((val*punch/20)*(int)(window-age)/(int)window)*((voice_mode[0]&4)?13:8)/10;
        }
        if(v->attack && age<v->attack)val=val*(int32_t)age/(int32_t)v->attack;
        if(voice_mode[0]&2){
            unsigned stop=v->len*68/100,tail=v->len*12/100+1;
            if(age>=stop)val=0;
            else if(stop-age<tail)val=val*(int32_t)(stop-age)/(int32_t)tail;
        }
        if(v->fade){
            v->fade=v->fade>drum_stride?v->fade-drum_stride:0;
            val=val*(int32_t)v->fade/64;
            if(!v->fade)v->stop=0;
        }
        sum+=val;
        if(!compact_fx && v->send_r)drum_send_r+=val*(int)v->send_r/100;
        if(v->send_d)drum_send_d+=val*(int)v->send_d/100;
        v->age+=v->age_step*drum_stride;
    }
    static VoiceFilter tone;
    static uint32_t previous=~0u,previous_stride;
    if(lead_edit_detent(edits,0)){
        if(previous!=edits || previous_stride!=drum_stride){
            voice_filter_set(&tone,voice_mode[0]&1,drum_filter_hz(voice_scale(1600,voice_gain[0][0])),32768);
            previous=edits;previous_stride=drum_stride;
        }
        sum=voice_filter(&tone,sum);
    }
    unsigned gain=(unsigned)city_timbres[voice_bank[0]].drv/2;
    if(gain){
        /* Keep a parallel dry transient ahead of the user drive stage. */
        const int32_t driven=drum_drive(sum,gain);
        sum=driven+(sum-driven)/8;
    }
    int drive=lead_edit_detent(edits,3);
    if(drive<0)sum=(int32_t)((int64_t)sum*voice_gain[0][3]>>16);
    if(drive>0)sum=(voice_mode[0]&8)?qa_clip16((int32_t)((int64_t)sum*voice_gain[0][3]>>16)):drum_drive(sum,voice_gain[0][3]/2);
    int32_t output=sum;
    const int32_t r=drum_send_r,d=drum_send_d;
    if(batch){
        /* The mixer consumes the endpoint directly on aligned ticks. */
        drum_previous=sum;previous_room=r;previous_delay=d;
        return sum;
    }
    if(drum_stride==4){
        drum_prior=drum_previous;room_prior=previous_room;delay_prior=previous_delay;
        output=drum_previous+(sum-drum_previous)/4;
        drum_send_r=previous_room+(r-previous_room)/4;
        drum_send_d=previous_delay+(d-previous_delay)/4;
    }else if(drum_stride==2){
        output=(sum+drum_previous)/2;
        drum_send_r=(previous_room+r)/2;drum_send_d=(previous_delay+d)/2;
    }
    previous_room=r;previous_delay=d;
    drum_previous=sum;
    return output;
}

static void drum_rate(unsigned stride)
{
    if(drum_stride==stride)return;
    drum_stride=stride;
    drum_pending=0;
    for(unsigned i=0;i<drum_live;++i){
        DrumVoice *v=&drum_pool[active_drums[i]];
        if(v->kind<3){
            v->control=0;
            voice_filter_set(&v->filter,v->kind,drum_filter_hz(v->inc/97392u),
                             voice_inv_q(v->q,65536,false,v->kind==2));
        }
    }
}

/* Decide once per hit, including hits brought forward by negative TIME. */
static void drum_sequence(unsigned city,unsigned slot,unsigned lane,unsigned step,
                          unsigned onset,unsigned frames)
{
    if(drum_muted(lane))return;
    unsigned repeats=1;
    int idx=shape_index(rule_key(city,slot,lane,step));
    if(idx>=0){
        const int8_t *v=step_shapes[idx].value;
        if(groove_bar%(1+v[1]) || (v[0] && melody_random()*100u/65536u>=(unsigned)(100+v[0])))return;
        repeats+=v[2];
        drum_tone=v[3];
    }
    const uint32_t random=pattern_hash((studio[HUMAN_SEED]<<20)+city*3072+slot*96+lane*16+step);
    if((step&1) && lane>=1 && lane<=4)onset+=frames*studio[HAT_SWING+lane-1]/100;
    if(studio[HUMAN_TIME])onset+=(random&255u)*studio[HUMAN_TIME]/64;
    if(studio[HUMAN_LEVEL])drum_shape[0]=stage_limit(drum_shape[0]+
        ((int)((random>>8)&255)-128)*studio[HUMAN_LEVEL]/2048,-10,10);
    if(studio[EU_LENGTH] && lane==studio[EU_LANE]){
        if(studio[EU_CHANCE] && pattern_hash(random+groove_bar)%100>=studio[EU_CHANCE])return;
        if(!(step&3))drum_shape[0]=stage_limit(drum_shape[0]+studio[EU_ACCENT]/13,-10,10);
    }
    unsigned velocity=700u+melody_random()*300u/65536u;
    if(repeats==1){
        roll_hit=audio_lite;
        drum_hit(lane,step,onset,velocity);
        roll_hit=false;
    }
    else{
        DrumRoll *r=rolls+lane;
        *r=(DrumRoll){repeats,frames,repeats,step,velocity,roll_clock+onset,drum_tone,{0}};
        memcpy(r->shape,drum_shape,sizeof drum_shape);
        if(!rolling || r->started<roll_due)roll_due=r->started;
        rolling|=1u<<lane;
    }
    drum_tone=0;
}
