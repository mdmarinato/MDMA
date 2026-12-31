/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stream_decoder.h"

extern void baseline_init(mp3dec_t *);
extern int baseline_decode(mp3dec_t *,const uint8_t *,int,mp3d_sample_t *,mp3dec_frame_info_t *);
extern void bounded_init(mp3dec_t *);
extern int bounded_decode(mp3dec_t *,const uint8_t *,int,mp3d_sample_t *,mp3dec_frame_info_t *);

int main(int argc,char **argv)
{
    assert(argc>1);
    unsigned frames=0,short_granules=0,max_frame=0;
    size_t samples=0;
    for(int f=1;f<argc;f++){
        FILE *in=fopen(argv[f],"rb");assert(in);
        mp3dec_t a={0},b={0};baseline_init(&a);bounded_init(&b);
        uint8_t data[RD_MAX_FRAME+4];int16_t left[2304],right[2304];
        for(;;){
            size_t got=fread(data,1,4,in);
            if(!got)break;
            assert(got==4);
            unsigned hz,channels,n=rd_header(data,&hz,&channels);
            assert(n>=4&&n<=RD_MAX_FRAME&&fread(data+4,1,n-4,in)==n-4);
            if(!frames){
                mp3dec_t bad={0};mp3dec_frame_info_t info={0};
                bounded_init(&bad);
                assert(!bounded_decode(&bad,data,(int)n-1,right,&info)&&!info.frame_bytes);
                data[n]=0;memset(&info,0,sizeof info);
                assert(!bounded_decode(&bad,data,(int)n+1,right,&info)&&!info.frame_bytes);
                uint8_t hold=data[2];data[2]&=15u;memset(&info,0,sizeof info);
                assert(!bounded_decode(&bad,data,(int)n,right,&info)&&!info.frame_bytes);
                data[2]=hold;
            }
            mp3dec_frame_info_t ia={0},ib={0};
            /* Uninitialized old granule values must not affect PCM.
             * Compare each decoded frame and the persistent reservoir,
             * overlap and QMF state, not just the final audio file. */
            memset(left,0x55,sizeof left);memset(right,0x55,sizeof right);
            int na=baseline_decode(&a,data,(int)n,left,&ia);
            int nb=bounded_decode(&b,data,(int)n,right,&ib);
            assert(na==nb&&!memcmp(&ia,&ib,sizeof ia));
            assert(!memcmp(left,right,sizeof left));
            assert(!memcmp(a.mdct_overlap,b.mdct_overlap,sizeof a.mdct_overlap));
            if(memcmp(a.qmf_state,b.qmf_state,sizeof a.qmf_state)){
                for(unsigned j=0;j<sizeof a.qmf_state/sizeof(float);j++)if(memcmp(a.qmf_state+j,b.qmf_state+j,sizeof(float))){
                    uint32_t x,y;memcpy(&x,a.qmf_state+j,4);memcpy(&y,b.qmf_state+j,4);
                    fprintf(stderr,"qmf mismatch fixture %d frame %u channel %u index %u bits %08x vs %08x\n",f,frames,channels,j,x,y);break;
                }
                assert(0&&"persistent decoder state differs");
            }
            assert(a.reserv==b.reserv&&a.reserv>=0&&a.reserv<=511);
            assert(!memcmp(a.reserv_buf,b.reserv_buf,(size_t)a.reserv));
            if(n>max_frame)max_frame=n;
            ++frames;short_granules+=(na==576);
            samples+=(size_t)na*channels;
        }
        assert(!ferror(in));fclose(in);
    }
    assert(frames>100&&samples>100000&&short_granules&&max_frame>=1440);
    printf("bounded scratch: %u MP3 frames, %zu PCM samples + decoder state bit-exact; max frame %u B; %u 576-frame blocks\n",
           frames,samples,max_frame,short_granules);
}
