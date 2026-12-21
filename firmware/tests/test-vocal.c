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
    vocal_compile("XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX");
    assert(strlen((const char *)vocal_score[vocal_bank])==80);
    printf("Vocal intro peak %u, release, loop, beat and 40-character expansion passed.\n",peak);
}
