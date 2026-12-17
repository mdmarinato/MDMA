/* SPDX-License-Identifier: GPL-3.0-only */
#define main panel_suite
#include "test-panel.c"
#undef main
#include <math.h>
static void check_render(void)
{
    unsigned peak=0;
    for(unsigned b=0;b<352;b++){
        int32_t pcm[512]={0};
        groove_audio(pcm,256,false);
        for(unsigned i=0;i<512;i++){
            assert(pcm[i]>=-32768 && pcm[i]<=32767);
            unsigned mag=pcm[i]<0?-pcm[i]:pcm[i];
            if(peak<mag)peak=mag;
        }
    }
    assert(peak>100);
}
static void check_phrases(void)
{
    const uint32_t rng=melody_rng;
    unsigned signatures[FACTORY_COUNT+RECIPE_COUNT]={0};
    studio[PHRASE_ACCENT]=86;
    studio[PLUCK_REPLY]=85;
    for(unsigned bank=0;bank<FACTORY_COUNT+RECIPE_COUNT;bank++){
        unsigned notes=0,replies=0,ties=0;
        for(unsigned i=0;i<64;i++){
            PhraseStep a=phrase_step(bank,1,0,i,0,1);
            PhraseStep b=phrase_step(bank,1,0,i+64,0,1);
            assert(a.note==b.note && a.reply==b.reply && a.velocity==b.velocity);
            if(a.note>0){
                if(i<16)signatures[bank]|=1u<<i;
                assert(a.note>=57 && a.note<=96 && a.velocity>=54 && a.velocity<=100 && !a.reply);
                ++notes;
            }
            if(a.note==STEP_TIE){
                assert(i && phrase_step(bank,1,0,i-1,0,1).note>0);
                ++ties;
            }
            if(a.reply){assert(a.note==STEP_REST);++replies;}
            if(i==60)assert(a.note==57);
        }
        assert(notes>=12 && notes<48 && replies && ties);
        for(unsigned j=0;j<bank;j++)assert(signatures[j]!=signatures[bank]);
        for(unsigned mode=1;mode<=3;mode++)for(unsigned scene=0;scene<4;scene++){
            for(unsigned i=0;i<64;i++){
                studio[PHRASE_DENSITY]=0;
                PhraseStep a=phrase_step(bank,scene,7,i,27,mode);
                PhraseStep b=phrase_step(bank,scene,7,i+(128u>>mode),27,mode);
                assert(a.note==b.note && a.reply==b.reply && a.velocity==b.velocity);
                assert(a.note<=96 && a.reply<=96);
                studio[PHRASE_DENSITY]=25;
                PhraseStep thin=phrase_step(bank,scene,7,i,27,mode);
                assert(thin.note<=0 || a.note>0);
                if(!(i&15))assert(thin.note>0);
            }
        }
        studio[PHRASE_DENSITY]=0;
    }
    assert(rng==melody_rng);
    memset((void *)studio,0,sizeof studio);
    puts("19 distinct rhythms, scale bounds, rests, ties, replies, density, cycles and RNG isolation passed");
}
static void check_bass(void)
{
    const uint32_t before=melody_rng;
    unsigned rhythms[FACTORY_COUNT+RECIPE_COUNT]={0};
    for(unsigned bank=0;bank<FACTORY_COUNT+RECIPE_COUNT;bank++){
        for(unsigned mode=1;mode<=3;mode++)for(unsigned scene=0;scene<4;scene++){
            int last=0;
            for(unsigned i=0;i<64;i++){
                unsigned v=0,w=0;
                int n=bass_phrase(bank,scene,bank&7,i,27,mode,&v);
                int other=bass_phrase(bank,scene,bank&7,i+(128u>>mode),27,mode,&w);
                assert(n==other && v==w);
                if(n>0){
                    assert(n>=56 && n<=68 && v>=76 && v<=112);
                    if(scene==1 && mode==1 && i<16)rhythms[bank]|=1u<<i;
                }else{
                    assert(!v);
                    assert(n==STEP_REST || (n==STEP_TIE && last>0));
                }
                if(!(i&15))assert(n==56 && v==112);
                last=n;
            }
        }
        for(unsigned j=0;j<bank;j++)assert(rhythms[bank]!=rhythms[j]);
    }
    assert(before==melody_rng);
    voice_edits(0);
    studio[BASS_GLIDE]=100;
    bass_strike(45,112,4800,5000,700);
    assert(acid.glide_len==0 && acid.held);
    for(unsigned i=0;i<128;i++)acid_render(true);
    bass_strike(52,89,4800,5000,700);
    assert(acid.glide_len==750);
    acid_render(false);
    bass_strike(45,112,4800,5000,700);
    assert(!acid.glide_len);
    acid=(Acid){0};
    studio[BASS_GLIDE]=0;
    puts("19 Bass rhythms, downbeats, tie ownership, cycles and portamento across rests passed");
}
static void check_arrangements(void)
{
    for(unsigned mode=4;mode<=6;mode++){
        unsigned bars=cycle_bars(mode);
        assert(bars==(4u<<(mode-4)));
        for(unsigned bank=0;bank<FACTORY_COUNT+RECIPE_COUNT;bank++){
            for(unsigned j=0;j<bank;j++){
                assert(arrangements[j].bass!=arrangements[bank].bass);
                assert(arrangements[j].lead!=arrangements[bank].lead);
            }
            for(unsigned scene=0;scene<4;scene++){
                unsigned lead=0,bass=0;
                for(unsigned i=0;i<16*bars;i++){
                    unsigned v=0,w=0;
                    int n=bass_phrase(bank,scene,0,i,0,mode,&v);
                    assert(n==bass_phrase(bank,scene,0,i+16*bars,0,mode,&w) && v==w);
                    PhraseStep a=phrase_step(bank,scene,0,i,0,mode);
                    PhraseStep b=phrase_step(bank,scene,0,i+16*bars,0,mode);
                    assert(a.note==b.note && a.velocity==b.velocity && a.reply==b.reply);
                    if(!(i&15))assert(n>0 && a.note>0);
                    if(i>=16 && i<32){
                        if(a.note>0)lead|=1u<<(i-16);
                        if(n>0)bass|=1u<<(i-16);
                    }
                }
                assert(lead==arrangements[bank].lead && bass==arrangements[bank].bass);
            }
        }
    }
}
int main(void)
{
    panel_defaults();
    panel_reset_city(0);
    const unsigned budget=256*TICKS_PER_FRAME;
    audio_budget(budget*74/100,256);
    assert(drum_stride==2 && !audio_lite);
    for(unsigned i=0;i<1300;i++)audio_budget(0,256);
    audio_budget(budget*62/100,256);
    for(unsigned i=0;i<1378;i++)audio_budget(0,256);
    assert(drum_stride==2);
    audio_budget(0,256);
    assert(drum_stride==1);
    const unsigned initial_room=room_gain;room_gain=0;
    audio_budget(budget,256);
    audio_budget(budget,256);
    audio_budget(budget,256);
    assert(drum_stride==4 && audio_lite && compact_fx);
    for(unsigned i=0;i<1379;i++)audio_budget(0,256);
    assert(drum_stride==1 && !audio_lite && !compact_fx && !phase_relief);
    room_gain=initial_room;
    for(unsigned l=0;l<6;l++)if(l!=4){
        for(unsigned i=0;i<128;i++)strip_color(l,1000,127);
        assert(fabs((double)strip_color(l,1000,127)-1000)<4);
        int edge=strip_color(l,-1000,127);
        assert(l?edge< -1000:edge> -1000);
    }
    check_phrases();check_bass();check_arrangements();
    studio[EU_PULSES]=5;studio[EU_LENGTH]=16;studio[EU_ROTATE]=3;
    panel_draft(0,1);
    const unsigned before=groove_patterns[0][0][0].hit[0];
    unsigned generated=before^draft.mask[0];
    assert(__builtin_popcount(generated)==5 && (generated&8));
    panel_draft(1,1);assert(draft.preview);
    panel_draft(2,1);assert(generated==(before^panel_kick[0][0]));
    undo_apply();assert(!panel_kick[0][0]);history_apply(true);assert(panel_kick[0][0]);
    for(unsigned n=0;n<8;n++){remember(UNDO_VARIATION,1,0);layer_variation[0][1]=n;}
    for(unsigned n=0;n<7;n++)undo_apply();
    assert(layer_variation[0][1]==1);
    for(unsigned n=0;n<6;n++)history_apply(true);
    assert(layer_variation[0][1]==7);
    uint32_t rng=groove_rng;
    routes[1][0]=(ModRoute){MOD_HOLD,MOD_PITCH,100,10};mod_mask=2;
    studio[MOD_SYNC]=1;groove_publish();
    mod_advance(0,256);int initial=mod_delta[1][MOD_PITCH];
    mod_advance(0,256);assert(initial==mod_delta[1][MOD_PITCH]);
    for(unsigned i=0;i<80;i++)mod_advance(0,256);
    assert(initial!=mod_delta[1][MOD_PITCH] && rng==groove_rng);
    int32_t impulse[512]={32000,-32000};
    studio[LIMITER]=2;delivery(impulse,256);
    assert(!impulse[0] && impulse[176]>27990 && impulse[176]<=28000);
    assert(impulse[177]==-impulse[176]);
    audio_lite=true;
    int32_t reduced[512]={32000,-32000};
    delivery(reduced,256);
    assert(!reduced[0] && reduced[176]==27000 && reduced[177]==-27000);
    /* Compare the optimized delay to a scalar reference across wrap points. */
    for(unsigned mode=1;mode<=2;mode++){
        studio[LIMITER]=mode;
        unsigned delay=mode*44,cursor=0;
        int32_t expected[88][2]={{0}};
        const unsigned blocks[]={1,43,5,23,129,256,11,88};
        for(unsigned b=0;b<sizeof blocks/sizeof blocks[0];b++){
            int32_t signal[512],reference[512];
            for(unsigned i=0;i<blocks[b];i++){
                for(unsigned c=0;c<2;c++){
                    reference[i*2+c]=expected[cursor][c]*27>>5;
                    expected[cursor][c]=signal[i*2+c]=(int)(pattern_hash(i*2+c+b)&65535)-32768;
                }
                cursor=(cursor+1)%delay;
            }
            delivery(signal,blocks[b]);
            assert(!memcmp(reference,signal,blocks[b]*2*sizeof(int32_t)));
        }
    }
    audio_lite=false;
    for(unsigned i=0;i<STUDIO_COUNT;i++)studio[i]=studio_limit[i];
    groove_enabled=63;stage_enabled=true;
    for(unsigned path=1;path<=5;path++){
        studio[XY_PATH]=path;studio[BASS_MODEL]=path%3;
        studio[DUCK_SOURCE]=0;studio[DUCK_TARGET]=0;
        select_scene(0,path%4);groove_publish();check_render();
    }
    puts("Studio paths, Euclidean draft, history, sample and hold, limiter delay and peak stress passed");
}
