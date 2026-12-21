/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#define MDMA_CAPTURE_TEST 1
#define MDMA_RADIO 1
#include "mdma_capture.h"
static unsigned wireless;
void mdma_network_mix(int32_t *o,uint32_t n,uint32_t gain)
{
    assert(gain==2048);
    if(wireless&1)for(unsigned i=0;i<n*2;i++)o[i]+=2000;
}
void mdma_bt_mix(int32_t *o,uint32_t n)
{
    if(wireless&2)for(unsigned i=0;i<n*2;i++)o[i]-=3000*(int)mdma_deck_b()/2048;
}
int main(void)
{
    int32_t out[512];
    for(wireless=0;wireless<3;wireless++){
        int input=wireless==1?2000:wireless==2?-3000:0;
        for(unsigned mode=0;mode<CAP_COUNT;mode++){
            capture_source=mode;
            for(unsigned i=0;i<512;i++)out[i]=i%2?12000:-12000;
            const int32_t *record=capture_render(out,256,2048);
            for(unsigned i=0;i<512;i++){
                int dry=i%2?12000:-12000;
                assert(out[i]==dry+input);
                out[i]=capture_gain(out[i],2048);
                assert(record[i]==(mode==CAP_MIX?out[i]:mode==CAP_SYNTH?dry/2:mode==CAP_RADIO?input/2:0));
            }
        }
    }
    // Both sources. Check the DAC and each host send independently.
    wireless=3;
    for(unsigned mode=0;mode<CAP_COUNT;mode++){
        capture_source=mode;
        for(unsigned pos=1;pos<=101;pos+=50){
            creative_deck_set(pos);
            for(unsigned i=0;i<512;i++)out[i]=10000;
            const int32_t *send=capture_render(out,256,2048);
            int dac=12000-150*(int)(pos-1);
            int radio=2000-50*(int)(pos-1);
            assert(out[510]==dac && out[511]==dac);
            int expected[]={dac,5000,radio/2,0};
            assert(send[511]==expected[mode]);
        }
        creative_deck_set(0);
        for(unsigned i=0;i<512;i++)out[i]=10000;
        capture_render(out,256,2048);
        assert(out[0]==12000/64-3000 && out[126]==9000 && out[511]==9000);
    }
    assert(capture_gain(48000,4096)==32767 && capture_gain(-48000,4096)==-32767);
}
