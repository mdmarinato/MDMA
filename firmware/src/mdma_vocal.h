/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "mdma_sample.h"
#include <stdint.h>

/* Original parallel-formant voice. Prepare a bounded phoneme score in the
 * foreground and publish one byte only when it is complete. No heap, floating
 * point, string parsing or network access in the audio path. */
enum { VOCAL_CHARS=40, VOCAL_PHONES=96, VOCAL_ONCE=0, VOCAL_LOOP, VOCAL_BEAT };
enum { SAY_STOP, SAY_BOOT, SAY_TEXT, SAY_WORD };
#define VOCAL_DEFAULT_TEXT "MDMA MAKE MUSIC NOT PROJECTS"
#define VOCAL_DEFAULT_CONTROLS {60,64,68,80}
static char vocal_text[VOCAL_CHARS+1]=VOCAL_DEFAULT_TEXT;
static uint8_t vocal_score[2][VOCAL_PHONES];
static volatile uint8_t vocal_bank,vocal_mode,vocal_active;
static volatile bool vocal_beat_on,vocal_arp_held;
#define VOCAL_ARP_HIT 128u
static volatile uint8_t vocal_control[4]=VOCAL_DEFAULT_CONTROLS;
static volatile uint32_t vocal_command;
static const char intro_phones[]="em di em Ei  mEik myuzik  nat prajekts";
static unsigned vocal_at, vocal_beat_note=12;
static volatile int8_t vocal_step_pitch[16];
static inline void vocal_beat_schedule(unsigned offset,unsigned step)
{
    vocal_beat_note=(unsigned)(12+vocal_step_pitch[step]);
    vocal_at=offset;
}
#define VOCAL_DEFAULT_STEPS 0x1111u
static volatile uint16_t vocal_steps=VOCAL_DEFAULT_STEPS;
static void vocal_send(unsigned action,unsigned note)
{
    vocal_command=((vocal_command+256u)&~255u)|(note<<2)|action;
}

static int vocal_match(const char *s,const char *word)
{
    int n=0;
    while(word[n] && s[n]==word[n])n++;
    return word[n]?0:n;
}

static void vocal_compile(const char *s)
{
    static const struct { const char *word,*phones; } words[]={
        {"MDMA","emdiemEi"},{"MAKE","mEik"},{"MUSIC","myuzik"},{"NOT","not"},
        {"PROJECTS","prajekts"},{"HELLO","helOu"},{"WORLD","werld"},{"LOVE","lav"},
        {"YOU","yu"},{"THE","da"},{"ONE","wan"},{"TWO","tu"},{"THREE","sri"},
        {"RADIO","rEidiOu"},{"HOUSE","haus"},{"DANCE","dens"},{"SOUND","saund"},
        {"BASS","bEis"},{"BEAT","bit"},{"TECHNO","tekno"},{"ACID","esid"}
    };
    static const struct { const char *pair,*sound; } pairs[]={
        {"CH","tS"},{"SH","S"},{"TH","s"},{"PH","f"},{"OO","u"},{"EE","i"},
        {"EA","i"},{"OU","au"},{"AI","Ei"},{"AY","Ei"},{"OW","Ou"},{"QU","kw"},
        {"NH","ny"},{"LH","ly"},{"SS","s"},{"RR","h"},{"CK","k"},{"NG","n"}
    };
    static const char letters[]="abkdefghijklmnopqrstuvwxyz";
    unsigned next=vocal_bank^1u,n=0;
    uint8_t *out=vocal_score[next];
    int boundary=1;
    while(*s && n<VOCAL_PHONES-1){
        const char *phones=0;
        if(*s<'A' || *s>'Z'){
            if(n && !boundary)out[n++]=' ';
            boundary=1;s++;continue;
        }
        if(boundary)for(unsigned i=0;i<sizeof words/sizeof *words;i++){
            int len=vocal_match(s,words[i].word);
            if(len && (s[len]<'A'||s[len]>'Z')){
                phones=words[i].phones;s+=len;break;
            }
        }
        boundary=0;
        if(!phones)for(unsigned i=0;i<sizeof pairs/sizeof *pairs;i++){
            if(vocal_match(s,pairs[i].pair)){phones=pairs[i].sound;s+=2;break;}
        }
        if(!phones){
            char c=*s++;
            if(c=='C' && (*s=='E'||*s=='I'))out[n++]='s';
            else if(c=='X')phones="ks";
            else out[n++]=c=='Q'?'k':letters[c-'A'];
        }
        if(phones)while(*phones && n<VOCAL_PHONES-1)out[n++]=*phones++;
    }
    out[n]=0;
    __asm__ volatile("" ::: "memory");
    vocal_bank=next;
}

/* First three resonances, sampled at 11025 Hz. Coefficient = round(
 * 16384 * r * cos(2 pi f / 11025)), radii .968, .952 and .93.
 * Duration in ms, pulse and noise gains, then three formant gains. */
typedef struct {int16_t c[3];uint8_t ms,pulse,noise,gain[3];} Phone;
static const Phone formants[128]={
    ['a']={{14279,12034,1355},92,96,0,{99,62,37}}, /* 790 1210 2600 Hz */
    ['e']={{15115,7702,922},88,94,0,{90,84,45}}, /* 540 1850 2650 Hz */
    ['E']={{15294,5946,-380},65,96,0,{84,98,63}}, /* 470 2070 2800 Hz */
    ['i']={{15628,3924,-2110},82,91,0,{65,115,82}}, /* 300 2310 3000 Hz */
    ['o']={{14880,13502,1182},85,96,0,{88,62,22}}, /* 620 920 2620 Hz */
    ['O']={{15245,13634,2131},68,98,0,{94,53,25}}, /* 490 890 2510 Hz */
    ['u']={{15597,14004,4335},95,94,0,{70,40,18}}, /* 320 800 2250 Hz */
    ['m']={{15699,12366,3917},82,74,0,{59,12,10}}, /* 250 1150 2300 Hz */
    ['n']={{15644,9690,1269},65,72,0,{64,16,17}}, /* 290 1580 2610 Hz */
    ['l']={{15508,12202,315},58,82,0,{67,41,27}}, /* 370 1180 2720 Hz */
    ['r']={{15364,12202,9534},52,90,0,{67,64,58}}, /* 440 1180 1570 Hz */
    ['y']={{15644,3492,-2110},37,83,0,{61,120,74}}, /* 290 2360 3000 Hz */
    ['w']={{15644,14082,4584},50,78,0,{66,44,20}}, /* 290 780 2220 Hz */
    ['s']={{8222,-7606,-13223},83,0,83,{9,75,116}}, /* 1800 3650 4600 Hz */
    ['S']={{12293,4438,-4231},86,0,88,{8,95,90}}, /* 1200 2250 3250 Hz */
    ['z']={{15508,-6253,-12770},72,45,54,{30,62,95}}, /* 370 3480 4500 Hz */
    ['j']={{15245,5115,-4231},64,55,73,{30,90,94}}, /* 490 2170 3250 Hz */
    ['f']={{13819,3579,-10561},70,0,60,{14,54,75}}, /* 900 2350 4100 Hz */
    ['v']={{15449,4010,-8895},62,55,42,{47,59,72}}, /* 400 2300 3850 Hz */
    ['h']={{14816,9690,-814},58,0,49,{59,43,32}}, /* 640 1580 2850 Hz */
    ['p']={{15001,12090,2646},47,0,98,{50,72,44}}, /* 580 1200 2450 Hz */
    ['b']={{15545,13132,3496},46,58,67,{62,36,45}}, /* 350 1000 2350 Hz */
    ['t']={{14880,-3903,-11742},42,0,104,{12,85,96}}, /* 620 3200 4300 Hz */
    ['d']={{15545,8086,-4231},47,66,105,{60,77,72}}, /* 350 1800 3250 Hz */
    ['k']={{14395,8462,488},56,0,119,{30,100,80}}, /* 760 1750 2700 Hz */
    ['g']={{15508,10034,3833},48,55,89,{45,78,65}}, /* 370 1530 2310 Hz */
    [' ']={{0,0,0},64,0,0,{0,0,0}}
};

typedef struct {
    uint32_t command,phase,noise;
    int32_t prev[3],older[3],coeff[3],old,out;
    unsigned index,remaining,duration,sub,release,delay,note,bank,word;
    uint8_t phone,kind;
} VocalVoice;
static VocalVoice vox;
static SessionEnvelope vocal_env;

static void vocal_start(unsigned kind,unsigned note)
{
    if(vox.bank!=vocal_bank)vox.word=0;
    vox.kind=kind;vox.note=note>24?24:note;vox.index=vox.remaining=vox.release=0;
    vox.bank=vocal_bank;
    vox.delay=kind==SAY_BOOT?1764:0;
    vox.noise=1703;vox.phase=0;
    if(kind!=SAY_BOOT)session_trigger(&vocal_env,session_mod[1]);
    vocal_active=kind;
}

/* The word cursor follows the transport. One trigger per quarter note. */
static void vocal_word(unsigned note)
{
    /* A manual audition owns the voice through the final word. */
    if(vox.kind==SAY_TEXT || vox.kind==SAY_BOOT)return;
    vocal_start(SAY_WORD,note);
    unsigned word=vox.word;
    const uint8_t *s=vocal_score[vox.bank];
    if(word>=VOCAL_PHONES || !s[word])word=0;
    vox.index=word;
    while(s[word] && s[word]!=' ')word++;
    vox.word=s[word]?word+1:0;
}

static int vocal_sample(void)
{
    const uint8_t *s=vox.kind==SAY_BOOT?(const uint8_t *)intro_phones:vocal_score[vox.bank];
    if(!vox.remaining){
        if(vox.kind!=SAY_BOOT && vox.bank!=vocal_bank){
            vox.bank=vocal_bank;s=vocal_score[vox.bank];vox.index=vox.word=0;
        }
        if(!s[vox.index] && vox.kind==SAY_TEXT && vocal_mode==VOCAL_LOOP){
            vox.index=0;
            session_trigger(&vocal_env,session_mod[1]);
        }
        unsigned code=s[vox.index];
        if(!code || (code==' ' && vox.kind==SAY_WORD)){
            vox.kind=vocal_active=0;return 0;
        }
        vox.phone=code;vox.index++;
        unsigned speed=vox.kind==SAY_BOOT?94:60+vocal_control[1];
        vox.duration=vox.remaining=formants[code].ms*1102u/speed;
    }
    /* The phoneme clock is 11.025 kHz. A release fits within the final
     * phone and never delays STOP, a new word, or the next loop. */
    if(vox.kind!=SAY_BOOT && session_mod[1][3] && !vocal_env.release &&
       (!s[vox.index] || (vox.kind==SAY_WORD && s[vox.index]==' '))){
        unsigned ticks=(vox.remaining+7)>>3;
        unsigned tail=(vox.duration*session_mod[1][3]+253)/254;
        if(vox.remaining<=tail)session_release(&vocal_env,ticks);
    }
    const Phone *p=&formants[vox.phone];
    unsigned age=vox.duration-vox.remaining--;
    int stop=vox.phone=='p'||vox.phone=='t'||vox.phone=='k'||vox.phone=='d'||vox.phone=='b'||vox.phone=='g';
    unsigned env=age<48?age:vox.remaining<48?vox.remaining:48;
    if(stop && age<vox.duration/2)env=0;
    int hz=vox.kind==SAY_BOOT?146-(int)vox.index:72+vocal_control[0];
    static const uint16_t ratios[]={512,542,575,609,645,683,724,767,813,861,912,967,
        1024,1085,1149,1218,1290,1367,1448,1534,1625,1722,1825,1933,2048};
    unsigned inc=(unsigned)hz*ratios[vox.note]*6u>>10;
    vox.phase+=inc;
    int pulse=vox.phase>=65536u;
    vox.phase&=65535u;
    vox.noise=vox.noise*1664525u+1013904223u;
    int noise=(int)(vox.noise>>24)-128;
    int breath=vox.kind==SAY_BOOT?68:vocal_control[2];
    int drive=pulse*(int)p->pulse*44+(noise*(p->noise*6+(p->pulse*(127-breath)>>5))>>6);
    int sum=0;
    static const int decay[3]={7676,7424,7085};
    for(unsigned k=0;k<3;k++){
        vox.coeff[k]+=(p->c[k]-vox.coeff[k])>>5;
        int y=drive+((vox.coeff[k]*vox.prev[k]-decay[k]*vox.older[k])>>13);
        if(y>32767)y=32767;
        if(y< -32767)y=-32767;
        vox.older[k]=vox.prev[k];vox.prev[k]=y;
        sum+=y*p->gain[k];
    }
    int output=(sum>>8)*(int)env>>6;
    return output*(vox.kind==SAY_BOOT?86:(int)vocal_control[3])>>7;
}

static void vocal_render(int32_t *lr,unsigned n)
{
    unsigned cmd=vocal_command;
    if(cmd!=vox.command){
        vox.command=cmd;
        if((cmd&3)==SAY_STOP){
            vox.release=64;vox.kind=0;vox.word=0;vocal_active=0;vocal_at=0;
        }else if((cmd&3)==SAY_WORD){
            /* Only a deliberate ARP key can interrupt a manual phrase. */
            if((cmd&VOCAL_ARP_HIT) && vox.kind==SAY_TEXT)vox.kind=0;
            vocal_word((cmd>>2)&31);
        }
        else vocal_start(cmd&3,(cmd>>2)&31);
    }
    int idle=!vox.kind && !vox.release && !vocal_at && !vox.out && !vox.old;
#ifdef MDMA_VOCAL_INSERT
    if(idle && !vocal_post_tail())return;
    const int process=vox.kind!=SAY_BOOT && post_begin(1);
#else
    if(idle)return;
#endif
    const int modulate=vox.kind!=SAY_BOOT && session_enabled(session_mod[1]);
    if(!modulate && vox.kind!=SAY_BOOT)session_bypass(&vocal_env,session_mod[1]);
    static unsigned gain=64;
    const unsigned target=mdma_session_muted?0:64;
    for(unsigned i=0;i<n;i++){
        if(!vocal_arp_held && vocal_at==i+1)vocal_word(vocal_beat_note);
        if(vox.delay && vox.kind){--vox.delay;continue;}
        if(!vox.sub){
            vox.old=vox.out;
            vox.out=vox.kind?vocal_sample():vox.release?vox.old*(int)(vox.release-1)/(int)vox.release:0;
            if(vox.release)--vox.release;
        }
        int y=vox.old+(((vox.out-vox.old)*(int)vox.sub)>>2);
        vox.sub=(vox.sub+1)&3u;
        if(modulate)y=y*session_gain(&vocal_env,session_mod[1])>>15;
        int pair[2]={y,y};
#ifdef MDMA_VOCAL_INSERT
        if(process)post_frame(1,pair,pair+1);
#endif
        if(vox.kind!=SAY_BOOT && (gain!=64 || target!=64)){
            gain=session_mute_step(gain,target);
            pair[0]=pair[0]*(int)gain>>6;
            pair[1]=pair[1]*(int)gain>>6;
        }
        for(unsigned j=0;j<2;j++){
            int v=lr[2*i+j]+pair[j];
            lr[2*i+j]=v>32767?32767:v< -32767?-32767:v;
        }
    }
    vocal_at=0;
}
