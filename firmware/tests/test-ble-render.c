// SPDX-License-Identifier: GPL-3.0-only
#include <assert.h>
#define DINGHY_HOST 1
#define MDMA_BLE_CLOCK_HOST_TEST 1
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
#define APP_VER "test"
#define main original_dinghy_main
#include "dinghy.c"
#undef main
int main(int argc,char **argv)
{
    panel_defaults();groove_publish();
    ble_clock_peer=1;ble_clock_leader=argc>1 && !strcmp(argv[1],"leader");
    int32_t out[512]={0};
    groove_enabled=0;app_audio(out,256);
    groove_enabled=GROOVE_DRUMS|GROOVE_BASS|GROOVE_LEAD;
    unsigned clocks=0;
    for(unsigned block=0;block<256;++block){
        memset(out,0,sizeof out);app_audio(out,256);
        BleClockEvent event;
        while(ble_clock_pop(&ble_clock_state,&event))clocks+=event.status==0xf8;
        assert(!ble_clock_state.fault);
        assert(fwrite(out,sizeof out,1,stdout)==1);
    }
    assert(ble_clock_leader?clocks>0:clocks==0);
}
