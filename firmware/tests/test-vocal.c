/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "mdma_vocal.h"
#include "mdma_display.h"

static unsigned render(int seconds,FILE *out)
{
    unsigned peak=0;
    for(int i=0;i<seconds*44100;i+=128){
        int32_t mix[256]={0};
        vocal_render(mix,128);
        for(int j=0;j<256;j+=2){
            int value=mix[j];
            assert(value==mix[j+1] && value>=-32767 && value<=32767);
            if(i==0 && out)assert(!value);
            int16_t mono=value/2;
            if(out)fwrite(&mono,sizeof mono,1,out);
            unsigned mag=value<0?-value:value;
            if(mag>peak)peak=mag;
        }
    }
    return peak;
}

static void beat_pcm(int32_t *mix,int pitched,int scheduled)
{
    vox=(VocalVoice){0};
    vocal_mode=VOCAL_BEAT;
    vocal_active=0;
    vocal_at=0;
    vocal_command=0;
    vocal_step_pitch[5]=(int8_t)pitched;
    if(scheduled)vocal_beat_schedule(1,5);
    else vocal_word(12); /* The pre-pitch BEAT always began a word at 12. */
    vocal_render(mix,1024);
    assert(vox.note==12+pitched);
}

static void test_beat_pitch(void)
{
    int32_t neutral[2048]={0},baseline[2048]={0},raised[2048]={0},lowered[2048]={0};
    vocal_compile("AAAAAAAA");
    beat_pcm(baseline,0,0);
    beat_pcm(neutral,0,1);
    beat_pcm(raised,12,1);
    beat_pcm(lowered,-12,1);
    assert(!memcmp(baseline,neutral,sizeof neutral));
    assert(memcmp(raised,neutral,sizeof neutral));
    assert(memcmp(lowered,neutral,sizeof neutral));
    session_mod[0][0]=127;
    memset(raised,0,sizeof raised);
    beat_pcm(raised,0,1);
    assert(!memcmp(raised,neutral,sizeof neutral)); /* Sample is independent */
    session_mod[1][0]=127;
    memset(raised,0,sizeof raised);
    beat_pcm(raised,0,1);
    assert(memcmp(raised,neutral,sizeof neutral));
    assert(vocal_env.env>0 && vocal_env.env<2048);
    session_mod[1][0]=0;
    session_mod[1][5]=127;
    session_mod[1][6]=127;
    session_mod[1][7]=64;
    memset(raised,0,sizeof raised);
    beat_pcm(raised,0,1);
    for(unsigned j=64;j<2048;j++)assert(!raised[j]);
    session_mod[1][5]=0;
    session_mod[1][9]=127;session_mod[1][10]=127;session_mod[1][11]=64;
    memset(raised,0,sizeof raised);beat_pcm(raised,0,1);
    for(unsigned j=64;j<2048;j++)assert(!raised[j]);
    session_mod[1][9]=0;
    session_mod[1][3]=127;
    vocal_compile("A");
    memset(raised,0,sizeof raised);
    beat_pcm(raised,0,1);
    assert(render(1,NULL)>0 && vocal_env.release && !vocal_active);
}

int main(int argc,char **argv)
{
    display_load(MDMA_DISPLAY_UNSET);
    assert(!silent_startup && saver_on && idle_minutes[saver_time]==5 && saver_speed==1 && saver_color==2);
    for(int word=0;word<=MDMA_DISPLAY_VALUE_MASK;word++){
        display_load(word);
        assert(saver_time<5 && saver_color<3 && saver_speed<3);
        if(((word>>2)&7)<5 && ((word>>5)&3)<3 && ((word>>7)&3)<3 && ((word>>9)&3)<SAVER_STYLES && ((word>>11)&3)<WALL_STYLES)
            assert(display_options()==word);
    }
    display_load(-1);assert(display_error);
    FILE *out=argc>1?fopen(argv[1],"wb"):NULL;
    vocal_compile(vocal_text);
    assert(!render(1,NULL));
    vocal_send(SAY_BOOT,12);
    unsigned peak=render(4,out);
    if(out)fclose(out);
    assert(peak>1000 && peak<30000 && !vocal_active && !render(1,NULL));
    vocal_mode=VOCAL_LOOP;
    vocal_compile("HI");
    vocal_send(SAY_TEXT,24);
    assert(render(2,NULL)>1000 && vocal_active);
    vocal_send(SAY_STOP,0);render(1,NULL);
    assert(!vocal_active && !render(1,NULL));
    vocal_mode=VOCAL_BEAT;
    vocal_compile("MAKE MUSIC");
    vocal_at=66;
    assert(render(1,NULL)>1000 && !vocal_active && vox.word==5);
    vocal_at=1;
    assert(render(1,NULL)>1000 && !vocal_active && !vox.word);
    /* A manual trigger must finish, even over automatic beat events. */
    for(int mode=VOCAL_ONCE;mode<=VOCAL_BEAT;mode+=2){
        vocal_mode=mode;
        vocal_send(SAY_TEXT,17);
        for(unsigned b=0;b<400;b++){
            int32_t mix[256]={0};
            if(mode==VOCAL_BEAT && b%20==0 && b<100)vocal_at=17;
            vocal_render(mix,128);
            if(!vocal_active)break;
        }
        assert(!vocal_active && vox.note==17 && vox.index==strlen((char*)vocal_score[vocal_bank]));
        vocal_send(SAY_TEXT,12);vocal_at=0;
        int32_t mix[256]={0};
        vocal_render(mix,128);assert(vocal_active==SAY_TEXT);
        vocal_send(SAY_STOP,0);vocal_at=1;
        assert(render(1,NULL)>0 && !vocal_active);
    }
    vocal_mode=VOCAL_BEAT;vocal_at=1;
    assert(render(1,NULL)>1000 && vox.word==5);
    vocal_mode=VOCAL_LOOP;vocal_send(SAY_TEXT,12);
    int32_t arp_mix[256]={0};
    vocal_render(arp_mix,128);assert(vocal_active==SAY_TEXT);
    vocal_arp_held=true;vocal_at=1;vocal_beat_note=4;
    vocal_send(SAY_WORD|VOCAL_ARP_HIT,19);vocal_render(arp_mix,128);
    assert(vocal_active==SAY_WORD && vox.note==19);
    vocal_arp_held=false;vocal_at=1;vocal_render(arp_mix,128);
    assert(vox.note==4);vocal_at=0;vocal_beat_note=12;
    vocal_compile("XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX");
    assert(strlen((const char *)vocal_score[vocal_bank])==80);
    /* An unfinished attack must not resume after bypass, even when
     * re-entering through the LFO rather than the envelope controls. */
    vocal_compile("AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA");
    vocal_mode=VOCAL_ONCE;
    session_mod[1][0]=127;
    vocal_send(SAY_TEXT,12);
    int32_t scratch[256]={0};
    for(int i=0;i<32;i++)vocal_render(scratch,128);
    assert(vocal_env.attack && vocal_env.env<5000);
    session_mod[1][0]=0;
    for(int i=0;i<344;i++)vocal_render(scratch,128);
    vocal_render(scratch,68);
    session_mod[1][5]=1;
    vocal_render(scratch,1);
    assert(vocal_active && !vocal_env.attack && vocal_env.gain>=32512*32);
    session_mod[1][5]=0;
    test_beat_pitch();
    printf("Vocal intro peak %u, release, loop, beat and 40-character expansion passed.\n",peak);
}
