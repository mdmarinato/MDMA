/* SPDX-License-Identifier: GPL-3.0-only
 * Offline parser + ingest + decoder entry point. PCM output is native rate. */
#include <stdio.h>
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#define MINIMP3_NO_SIMD
#include "stream_decoder.h"
static RadioIngest radio;
static RadioDecoder decoder;
static unsigned tries,blocks;
static int output(void *ctx,const int16_t *p,unsigned n,unsigned channels,unsigned hz)
{
    (void)hz;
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
int main(void)
{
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
    if(ferror(stdin)||!ri_eof(&radio,epoch)||pump(epoch)!=RD_DONE||fflush(stdout))return 1;
    fprintf(stderr,"stream frames=%u hz=%u channels=%u blocked=%u decoder_bytes=%zu\n",
            decoder.frames,decoder.hz,decoder.channels,blocks,sizeof decoder);
    return !blocks;
}
