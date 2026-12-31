/* SPDX-License-Identifier: GPL-3.0-only
 * Host relative-cost measurement only. Input pre-generated nonmusical
 * MP3 fixture, no IO in timed span, no device deadline claim. */
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "stream_decoder.h"
#define DECL(k) void init##k(mp3dec_t *);int decode##k(mp3dec_t *,const uint8_t *,int,mp3d_sample_t *,mp3dec_frame_info_t *)
DECL(2);DECL(6);
typedef void (*Init)(mp3dec_t *);
typedef int (*Decode)(mp3dec_t *,const uint8_t *,int,mp3d_sample_t *,mp3dec_frame_info_t *);
static volatile unsigned check_sink;
static uint64_t stamp(void)
{struct timespec ts;assert(!clock_gettime(CLOCK_MONOTONIC,&ts));return (uint64_t)ts.tv_sec*1000000000u+(unsigned)ts.tv_nsec;}
static uint64_t trial(const uint8_t *data,size_t n,Init init,Decode decode,unsigned reps,unsigned *frames)
{
    uint64_t start=stamp();unsigned count=0;
    for(unsigned k=0;k<reps;k++){
        mp3dec_t dec={0};init(&dec);int16_t pcm[2304];
        for(size_t at=0;at<n;){
            assert(n-at>=4);unsigned hz,ch,bytes=rd_header(data+at,&hz,&ch);mp3dec_frame_info_t info={0};
            assert(bytes>=4&&at+bytes<=n&&decode(&dec,data+at,(int)bytes,pcm,&info)>0);
            check_sink+=(uint16_t)pcm[0];at+=bytes;++count;
        }
    }
    *frames=count;return stamp()-start;
}
int main(int argc,char **argv)
{
    assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);
    uint8_t *buf=malloc(1000000);assert(buf);size_t n=fread(buf,1,1000000,f);assert(n>100000&&n<1000000&&feof(f));fclose(f);
    Init in[]={init2,init6};Decode de[]={decode2,decode6};
    uint64_t results[2][3];unsigned frames=0;
    for(unsigned r=0;r<3;r++)for(unsigned j=0;j<2;j++){
        unsigned k=(r+j)%2;results[k][r]=trial(buf,n,in[k],de[k],40,&frames);
    }
    for(unsigned k=0;k<2;k++){
        uint64_t a=results[k][0],b=results[k][1],c=results[k][2];
        if(a>b){uint64_t x=a;a=b;b=x;}if(b>c){uint64_t x=b;b=c;c=x;}if(a>b)b=a;
        printf("host median synthesis chunk %u: %llu ns/frame over %u decoded frames per trial (not target timing)\n",k?6u:2u,(unsigned long long)(b/frames),frames);
    }
    free(buf);
}
