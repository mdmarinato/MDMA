// SPDX-License-Identifier: GPL-3.0-only
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include "../src/mdma_bluetooth_out.h"
#include "oi_codec_sbc.h"

#define FELUCCA_BT_AUDIO 1
#define HALF_FRAMES 256
#define SY_TPS_Q8 (24000000u*256u/44100u)
#define BP_TXB 339
#define BP_MQB 332
enum { BA_AV_READY=1, BA_CH_MEDIA=0, BTI_M_CONN=1, BTI_INQ_RUN=1 };
static struct { int stage,paused; struct { unsigned dcid; } ch[1]; uint8_t conf[4]; } ba;
static struct { int mode; } bti;
static struct { int phase; } bti_st;
static struct { int stopping; unsigned slots5; } bp;
static struct { unsigned w,r; } bp_mq;
static int bp_media_queue(const uint8_t *,uint32_t);
#include "media.h"

static unsigned packets,decoded;
static OI_CODEC_SBC_DECODER_CONTEXT decoder;
static uint32_t storage[CODEC_DATA_WORDS(2, SBC_CODEC_FAST_FILTER_BUFFERS)];
static double energy[2];

static int bp_media_queue(const uint8_t *p,uint32_t n)
{
    assert(n<=BP_MQB && n==17+3*105 && (p[0]+(p[1]<<8))==n-4);
    assert(p[2]==0x41 && p[3]==0 && p[4]==0x80 && p[5]==0x60);
    assert(((p[6]<<8)|p[7])==packets && p[16]==3);
    assert((((uint32_t)p[8]<<24)|(p[9]<<16)|(p[10]<<8)|p[11])==decoded*128);
    uint32_t left=n-17;
    const OI_BYTE *data=p+17;
    for(unsigned i=0;i<3;i++){
        int16_t pcm[256];
        uint32_t size=sizeof pcm;
        assert(OI_CODEC_SBC_DecodeFrame(&decoder,&data,&left,pcm,&size)==OI_OK);
        assert(size==sizeof pcm);
        for(unsigned j=0;j<256;j++)energy[j&1]+=(double)pcm[j]*pcm[j];
        decoded++;
    }
    assert(!left);
    packets++;
    return 1;
}

int main(void)
{
    static struct mdma_bt_out q;
    int32_t mix[512]={0},scratch[256];
    mdma_bt_out_capture(&q,mix,256);
    assert(!q.write);
    mdma_bt_out_reset(&q,1);
    q.read=q.write=UINT32_MAX-63;
    mix[0]=INT32_MAX;mix[1]=INT32_MIN;
    mdma_bt_out_capture(&q,mix,127);
    assert(!mdma_bt_out_poll(&q,scratch,bt_audio_feed));
    mdma_bt_out_capture(&q,mix,1);
    assert(mdma_bt_out_poll(&q,scratch,bt_audio_feed)==-1 && !q.running);
    assert(scratch[0]==32767 && scratch[1]==-32768);
    mdma_bt_out_reset(&q,1);
    for(int i=0;i<5;i++)mdma_bt_out_capture(&q,mix,256);
    assert(q.dropped==1 && q.write==BT_OUT_CAPACITY);
    mdma_bt_out_reset(&q,1);
    ba.stage=BA_AV_READY;ba.ch[0].dcid=0x41;ba.conf[2]=2;ba.conf[3]=53;
    bti.mode=BTI_M_CONN;bti_st.phase=BTI_INQ_RUN;bp.slots5=2;
    assert(OI_CODEC_SBC_DecoderReset(&decoder,storage,sizeof storage,2,2,FALSE)==OI_OK);
    for(unsigned j=0;j<90;j++){
        for(unsigned i=0;i<256;i++){
            mix[2*i]=(int32_t)(12000*sin((j*256+i)*2*M_PI*440/44100));
            mix[2*i+1]=0;
        }
        mdma_bt_out_capture(&q,mix,256);
        assert(mdma_bt_out_poll(&q,scratch,bt_audio_feed)==1);
        assert(mdma_bt_out_poll(&q,scratch,bt_audio_feed)==1);
    }
    assert(packets==60 && decoded==180 && !q.dropped && energy[0]>1e10 && energy[1]<energy[0]/1000);
    bp.stopping=1;
    mdma_bt_out_capture(&q,mix,256);
    assert(mdma_bt_out_poll(&q,scratch,bt_audio_feed)==-1 && !q.running);
    printf("BT OUT media: %u packets, %u SBC frames decoded, %zu bytes queue + scratch\n",packets,decoded,sizeof q+sizeof scratch);
}
