/* SPDX-License-Identifier: GPL-3.0-only */
#include "mdma_native_audio_diag.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
    NativeAudioWindow w={0};NativeAudioReport r;
    naw_observe(&w,0,0,0,100,3,800,139264);assert(!naw_report(&w,0,&r));
    naw_observe(&w,1,0,100,100,3,800,139264);assert(!naw_report(&w,1,&r));
    naw_observe(&w,2,1,UINT32_MAX-2,UINT32_MAX-4,UINT32_MAX,1000,139264);
    assert(naw_report(&w,2,&r)&&r.state==NAW_ACTIVE&&!r.blocks&&!r.overruns);
    naw_observe(&w,2,1,7,5,0,1200,139264);
    assert(naw_report(&w,2,&r)&&r.ms==10&&r.blocks==10&&r.overruns==1&&r.global_max_ticks==1200);
    naw_observe(&w,2,0,17,9,0,1400,139264);
    assert(naw_report(&w,2,&r)&&r.state==NAW_COMPLETE&&r.ms==20&&r.blocks==14);
    naw_observe(&w,2,0,99,50,4,2000,139264);
    assert(naw_report(&w,2,&r)&&r.ms==20&&r.global_max_ticks==1400);
    naw_observe(&w,3,1,100,50,4,2000,139264);assert(!naw_report(&w,2,&r));
    naw_observe(&w,3,1,101,51,7,2000,139264);assert(naw_report(&w,3,&r)&&r.state==NAW_INVALID);
    naw_observe(&w,4,1,0,0,0,2000,139264);naw_observe(&w,4,1,86400000u,100,0,2000,139264);
    assert(naw_report(&w,4,&r)&&r.state==NAW_INVALID);
    puts("audio ISR window: synthetic counter wraps, observed start/stop, stale epoch, impossible delta and duration guard");
}
