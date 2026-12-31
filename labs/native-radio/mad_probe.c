/* SPDX-License-Identifier: GPL-3.0-only
 * Separate local evaluation of pinned GPL-2.0-or-later libmad. No vendor
 * source is copied into MDMA; no production decoder is selected. */
#include <stdint.h>
#include <stddef.h>
#include "fixed.h"
#include "stream.h"
#include "frame.h"
#include "synth.h"
#ifndef MAD_PROBE_TARGET
#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#endif
#ifdef MAD_PROBE_TARGET
#define MAD_POOL __attribute__((section(".pool"),aligned(4)))
#else
#define MAD_POOL
#endif
struct mad_stream probe_stream MAD_POOL;
struct mad_frame probe_frame MAD_POOL;
struct mad_synth probe_synth MAD_POOL;
unsigned char probe_main_data[MAD_BUFFER_MDLEN] MAD_POOL;
mad_fixed_t probe_overlap[2][32][18] MAD_POOL;

void mad_probe_init(void)
{
    mad_stream_init(&probe_stream);
    mad_frame_init(&probe_frame);
    mad_synth_init(&probe_synth);
    probe_stream.main_data=&probe_main_data;
    probe_frame.overlap=&probe_overlap;
    /* In this proof the storage is static zero-initialized and single-use.
     * Never call finish on these caller-owned buffers. */
}
int mad_probe_decode(const unsigned char *input,size_t length)
{
    mad_stream_buffer(&probe_stream,input,(unsigned long)length);
    int status=mad_frame_decode(&probe_frame,&probe_stream);
    if(!status)mad_synth_frame(&probe_synth,&probe_frame);
    return status;
}
#ifndef MAD_PROBE_TARGET
/* Direct allocator calls by the linked decoder must never be reached.
 * libc's internal I/O allocations aren't wrapped. */
void *__wrap_malloc(size_t n){(void)n;abort();}
void *__wrap_calloc(size_t n,size_t size){(void)n;(void)size;abort();}
void __wrap_free(void *p){(void)p;abort();}
static uint8_t input[131072+MAD_BUFFER_GUARD];
static int16_t pcm16(mad_fixed_t sample)
{
    if(sample>=MAD_F_ONE)return 32767;
    if(sample<=-MAD_F_ONE)return -32768;
    int64_t v=(int64_t)sample+((int64_t)1<<(MAD_F_FRACBITS-16));
    v>>=MAD_F_FRACBITS+1-16;
    if(v>32767)v=32767;
    return (int16_t)v;
}
int main(int argc,char **argv)
{
    assert(argc==3);
    FILE *in=fopen(argv[1],"rb"),*out=fopen(argv[2],"wb");assert(in&&out);
    size_t n=fread(input,1,sizeof input-MAD_BUFFER_GUARD,in);assert(n&&n<sizeof input-MAD_BUFFER_GUARD&&feof(in));
    fclose(in);mad_probe_init();
    mad_stream_buffer(&probe_stream,input,n+MAD_BUFFER_GUARD);
    unsigned frames=0,samples=0,hz=0,ch=0;
    for(;;){
        if(probe_stream.next_frame==input+n)break;
        assert(probe_stream.next_frame>=input&&probe_stream.next_frame<input+n);
        if(mad_frame_decode(&probe_frame,&probe_stream)){
            if(probe_stream.error==MAD_ERROR_BUFLEN)break;
            fprintf(stderr,"libmad decode error: %x\n",probe_stream.error);return 1;
        }
        mad_synth_frame(&probe_synth,&probe_frame);
        struct mad_pcm *p=&probe_synth.pcm;
        if(!frames){hz=p->samplerate;ch=p->channels;}
        assert(p->samplerate==hz&&p->channels==ch&&(ch==1||ch==2)&&p->length<=1152);
        for(unsigned i=0;i<p->length;i++)for(unsigned j=0;j<ch;j++){
            int16_t y=pcm16(p->samples[j][i]);assert(fwrite(&y,2,1,out)==1);
        }
        ++frames;samples+=p->length;
    }
    assert(frames&&fclose(out)==0);
    printf("libmad fixed-point: %u frames, %u samples/ch, %u Hz, %u ch; caller-owned decode buffers\n",frames,samples,hz,ch);
}
#endif
