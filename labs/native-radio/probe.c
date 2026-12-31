/* SPDX-License-Identifier: GPL-3.0-only
 * Offline decoder/memory probe, not yet integrated into device firmware. */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#define MINIMP3_NO_SIMD
#include "minimp3.h"

enum { WINDOW=6144 };
static mp3dec_t decoder;
static uint8_t input[WINDOW];
static int16_t pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];

int main(int argc,char **argv)
{
    if(argc!=2 && argc!=3) return 2;
    FILE *f=fopen(argv[1],"rb");
    if(!f) return 2;
    FILE *out=argc==3?fopen(argv[2],"wb"):0;
    if(argc==3&&!out){fclose(f);return 2;}
    mp3dec_init(&decoder);
    size_t used=0;
    unsigned frames=0, samples=0, hz=0, channels=0, peak=0;
    int rc=0;
    while(1) {
        used+=fread(input+used,1,WINDOW-used,f);
        if(ferror(f)){rc=2;break;}
        if(!used) break;
        mp3dec_frame_info_t info;
        int decoded=mp3dec_decode_frame(&decoder,input,(int)used,pcm,&info);
        if(info.frame_bytes<0 || (size_t)info.frame_bytes>used){rc=3;break;}
        if(decoded>0){
            if(info.channels<1 || info.channels>2 || decoded>1152 ||
               (hz && hz!=(unsigned)info.hz) ||
               (channels && channels!=(unsigned)info.channels)){rc=3;break;}
            hz=(unsigned)info.hz;channels=(unsigned)info.channels;
            ++frames;samples+=(unsigned)decoded;
            if(out && fwrite(pcm,sizeof *pcm,(size_t)decoded*info.channels,out)!=(size_t)decoded*info.channels){rc=2;break;}
            for(int i=0;i<decoded*info.channels;i++){
                unsigned amplitude=pcm[i]<0?(unsigned)-(int)pcm[i]:(unsigned)pcm[i];
                if(amplitude>peak)peak=amplitude;
            }
        }
        if(!info.frame_bytes){ if(!feof(f))rc=3;break; }
        used-=(size_t)info.frame_bytes;
        memmove(input,input+info.frame_bytes,used);
    }
    fclose(f);
    if(out && fclose(out))rc=2;
    printf("frames=%u samples=%u hz=%u channels=%u peak=%u static_bytes=%zu\n",
        frames,samples,hz,channels,peak,sizeof decoder+sizeof input+sizeof pcm);
    return rc?rc:(!frames||!peak);
}
