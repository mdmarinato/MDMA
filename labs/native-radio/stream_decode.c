/* SPDX-License-Identifier: GPL-3.0-only
 * Offline parser + ingest + decoder entry point. PCM output is native rate. */
#include <stdio.h>
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#define MINIMP3_NO_SIMD
#include "stream_decoder.h"
#include "resample.h"
static RadioIngest radio;
static RadioDecoder decoder;
static unsigned tries,blocks,stereo44100,frame_calls;
static size_t consumed;
static RadioResampler resampler;
static int stereo_frame(void *ctx,int16_t l,int16_t r)
{
    if(++frame_calls%13==0){++blocks;return 0;}
    int16_t frame[2]={l,r};
    return fwrite(frame,sizeof frame,1,ctx)==1;
}
static int output(void *ctx,const int16_t *p,unsigned n,unsigned channels,unsigned hz)
{
    if(stereo44100){
        if(!resampler.hz&&!rs_begin(&resampler,hz,channels))return 0;
        if(resampler.hz!=hz||resampler.channels!=channels||consumed>n)return 0;
        consumed+=rs_push(&resampler,p+consumed*channels,n-consumed,stereo_frame,ctx);
        if(consumed!=n)return 0;
        consumed=0;return 1;
    }
    /* Exercise retained PCM on every other delivery, independent of input. */
    if(!(tries++&1)){++blocks;return 0;}
    return fwrite(p,channels*sizeof *p,n,ctx)==n;
}
static int pump(uint32_t epoch)
{
    for(unsigned i=0;i<10000;i++){
        int s=rd_step(&decoder,&radio,epoch,output,stdout);
        if(s==RD_ERROR||ferror(stdout))return RD_ERROR;
        if(s==RD_WAIT||s==RD_DONE)return s;
    }
    return RD_ERROR;
}
int main(int argc,char **argv)
{
    if(argc==2&&!strcmp(argv[1],"--stereo44100"))stereo44100=1;
    else if(argc!=1)return 2;
    uint32_t epoch=ri_begin(&radio);rd_begin(&decoder,epoch);
    unsigned char buf[137];size_t n;
    while((n=fread(buf,1,sizeof buf,stdin))!=0){
        size_t at=0;
        while(at<n){
            size_t got=ri_feed(&radio,epoch,buf+at,n-at);at+=got;
            int s=pump(epoch);
            if(s==RD_ERROR||(!got&&s==RD_DONE)||(!got&&radio.used==RI_CAP))return 1;
        }
    }
    if(ferror(stdin)||!ri_eof(&radio,epoch)||pump(epoch)!=RD_DONE)return 1;
    if(stereo44100){
        if(!resampler.hz)return 1;
        while(!rs_finish(&resampler,stereo_frame,stdout))if(ferror(stdout))return 1;
    }
    if(fflush(stdout))return 1;
    fprintf(stderr,"stream frames=%u hz=%u channels=%u blocked=%u decoder_bytes=%zu\n",
            decoder.frames,decoder.hz,decoder.channels,blocks,sizeof decoder);
    return !blocks;
}
