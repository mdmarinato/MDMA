/* SPDX-License-Identifier: GPL-3.0-only
 * Foreground-only MP3 frame decoder, one step at a time; no allocations.
 * minimp3's own implementation is linked by the caller (CC0). */
#ifndef MDMA_RADIO_DECODER_H
#define MDMA_RADIO_DECODER_H
#include "ingest.h"
#include "minimp3.h"
enum { RD_WAIT, RD_PROGRESS, RD_BLOCKED, RD_DONE, RD_ERROR };
enum { RD_MAX_FRAME=1441, RD_SKIP_LIMIT=8192, RD_SCAN_BYTES=256 };
typedef int (*RadioPcmSink)(void *, const int16_t *, unsigned, unsigned, unsigned);
typedef struct {
    mp3dec_t decoder;
    uint8_t input[RD_MAX_FRAME+4];
    int16_t pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];
    uint32_t epoch, skipped;
    unsigned pending, channels, hz, synchronized, failed, frames;
} RadioDecoder;
static inline unsigned rd_header(const uint8_t *p,unsigned *hz,unsigned *channels)
{
    static const unsigned rates[]={44100,48000,32000};
    static const unsigned kbps1[]={0,32,40,48,56,64,80,96,112,128,160,192,224,256,320};
    static const unsigned kbps2[]={0,8,16,24,32,40,48,56,64,80,96,112,128,144,160};
    unsigned version=(p[1]>>3)&3,layer=(p[1]>>1)&3,b=(p[2]>>4)&15,s=(p[2]>>2)&3;
    if(p[0]!=255||(p[1]&224)!=224||version==1||layer!=1||!b||b==15||s==3)return 0;
    *hz=rates[s]>>(version==3?0:version==2?1:2);
    *channels=(p[3]>>6)==3?1:2;
    return ((version==3?144000u*kbps1[b]:72000u*kbps2[b])/ *hz)+((p[2]>>1)&1);
}
static inline void rd_begin(RadioDecoder *d,uint32_t epoch)
{
    memset(d,0,sizeof *d);mp3dec_init(&d->decoder);d->epoch=epoch;
}
static inline int rd_fail(RadioDecoder *d){d->pending=0;d->failed=1;return RD_ERROR;}
/* The first header was rejected. Reuse this peek to skip a bounded
 * run of impossible starts, preserving every plausible candidate and
 * the last three bytes for a header split across feeds. The generation's
 * consecutive skip limit counts bytes, never service calls. */
static inline int rd_skip(RadioDecoder *d,RadioIngest *r,uint32_t epoch,size_t n)
{
    if(d->synchronized){d->synchronized=0;mp3dec_init(&d->decoder);}
    if(d->skipped>=RD_SKIP_LIMIT)return rd_fail(d);
    size_t count=1,limit=n-3;
    if(limit>RD_SCAN_BYTES)limit=RD_SCAN_BYTES;
    if(limit>RD_SKIP_LIMIT-d->skipped)limit=RD_SKIP_LIMIT-d->skipped;
    while(count<limit){
        unsigned hz,channels;
        if(d->input[count]==255&&rd_header(d->input+count,&hz,&channels))break;
        ++count;
    }
    if(!ri_consume(r,epoch,count))return rd_fail(d);
    d->skipped+=(uint32_t)count;
    return RD_PROGRESS;
}
static inline int rd_step(RadioDecoder *d,RadioIngest *r,uint32_t epoch,RadioPcmSink sink,void *ctx)
{
    if(epoch!=d->epoch||epoch!=r->epoch||!r->active||r->http.state==RH_ERROR||r->http.state==RH_REDIRECT||d->failed)
        return rd_fail(d);
    if(d->pending){
        if(!sink||!sink(ctx,d->pcm,d->pending,d->channels,d->hz))return RD_BLOCKED;
        d->pending=0;return RD_PROGRESS;
    }
    size_t n=ri_peek(r,epoch,d->input,sizeof d->input);
    int eof=r->http.state==RH_DONE;
    if(!n)return eof?(d->frames?RD_DONE:rd_fail(d)):RD_WAIT;
    if(n<4)return eof?rd_fail(d):RD_WAIT;
    unsigned hz,channels;
    unsigned bytes=rd_header(d->input,&hz,&channels);
    if(!bytes||bytes>RD_MAX_FRAME)return rd_skip(d,r,epoch,n);
    if(n<bytes)return eof?rd_fail(d):RD_WAIT;
    if(!d->synchronized){
        if(n<bytes+4){
            if(!eof)return RD_WAIT;
            if(n!=bytes)return rd_fail(d);
        }else{
            unsigned next_hz,next_channels;
            if(!rd_header(d->input+bytes,&next_hz,&next_channels)||next_hz!=hz||next_channels!=channels)
                return rd_skip(d,r,epoch,n);
        }
    }
    /* Changing sample format mid-generation is an explicit error; prevents
     * the downstream resampler from joining incompatible PCM timelines. */
    if((d->hz&&d->hz!=hz)||(d->channels&&d->channels!=channels))return rd_fail(d);
    mp3dec_frame_info_t info={0};
    int decoded=mp3dec_decode_frame(&d->decoder,d->input,(int)bytes,d->pcm,&info);
    if(info.frame_offset||info.frame_bytes!=(int)bytes||info.hz!=(int)hz||
       info.channels!=(int)channels||decoded<0||decoded>1152)return rd_fail(d);
    if(!ri_consume(r,epoch,bytes))return rd_fail(d);
    d->hz=hz;d->channels=channels;d->synchronized=1;d->skipped=0;
    if(decoded){d->pending=(unsigned)decoded;++d->frames;}
    return RD_PROGRESS;
}
#endif
