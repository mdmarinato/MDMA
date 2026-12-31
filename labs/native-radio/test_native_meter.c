/* SPDX-License-Identifier: GPL-3.0-only
 * Real native receiver mixer drives the actual panel meter functions.
 * Canvas and LCD are bounded host stubs, not device output. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define MDMA_NATIVE_UI_LAB 1
#include "mdma_native_ui.h"
#include "mdma_native_pcm_diag.h"
extern volatile unsigned mdma_radio_level,mdma_radio_peak;
extern int hub_active(void),hub_open(uint32_t);
extern void hub_close(void);
extern uint32_t test_pcm_begin(void);
extern int test_pcm_write(void *,uint32_t,const uint8_t *,uint32_t);
extern int test_pcm_stop(uint32_t),test_pcm_report(uint32_t,NativePcmReport *);
extern void test_pcm_mix(int32_t *,unsigned);
static uint32_t epoch;
int mdma_native_ui_running(void)
{NativePcmReport p;return test_pcm_report(epoch,&p)&&p.active;}
static NativeRadioUi native_radio_ui;
static unsigned radio_screen,blits,draw_width,rects,active_city,panel_skin;
static int blit_x,blit_y;
enum { SKIN_CLASSIC=0,C_WHITE=65535,PANEL_DIM=1,ALIGN_LEFT,ALIGN_RIGHT };
static uint16_t panel_city_colour(unsigned c){(void)c;return 0x1234;}
static void panel_uint(char *out,unsigned n){sprintf(out,"%u",n);}
static unsigned panel_text_length(const char *s){return (unsigned)strlen(s);}
static void panel_text(int x,int y,int size,uint16_t ink,int align,const char *s)
{(void)x;(void)y;(void)size;(void)ink;(void)align;(void)s;}
static void cv_begin(int w,int h,uint16_t c){assert(w==55&&h==6&&c==PANEL_DIM);draw_width=0;}
static void cv_rect(int x,int y,int w,int h,uint16_t c)
{(void)x;(void)y;assert(w>=0&&w<=55&&h==6);if(c!=PANEL_DIM)draw_width=(unsigned)w;++rects;}
static void panel_blit(int x,int y){++blits;blit_x=x;blit_y=y;}
#include "mdma_radio_meter.h"
int main(void)
{
    assert(!hub_active());
    native_radio_ui.mode=1;
    radio_level_line(194,0x1234);assert(!radio_vu_width);
    epoch=test_pcm_begin();assert(epoch&&mdma_native_ui_running());
    int16_t pcm[2048*2];for(unsigned i=0;i<4096;i++)pcm[i]=i&1?-8192:8192;
    assert(test_pcm_write(0,epoch,(const uint8_t*)pcm,sizeof pcm)==1);
    assert(test_pcm_write(0,epoch,(const uint8_t*)pcm,sizeof pcm)==1);
    int32_t out[512]={0};test_pcm_mix(out,256);
    assert(!hub_active()&&mdma_radio_peak==8192&&radio_meter_width()==27);
    radio_live_meter();assert(radio_vu_width==27&&draw_width==27&&blits==1&&blit_x==135&&blit_y==188);
    radio_live_meter();assert(blits==1); /* same pixel width: no redundant redraw */
    mdma_radio_level=0;radio_live_meter();assert(!radio_vu_width&&blits==2&&!draw_width);
    mdma_radio_level=100;radio_live_meter();assert(radio_vu_width==27&&blits==3);
    radio_screen=1;radio_live_meter();assert(blits==3);radio_screen=0;
    assert(test_pcm_stop(epoch));radio_live_meter();assert(!radio_vu_width&&blits==4&&!draw_width);
    native_radio_ui.mode=0;assert(hub_open(0xc0000201u)==0);
    mdma_radio_peak=16384;radio_live_meter();assert(radio_vu_width==55&&blits==5);
    mdma_radio_peak=0;radio_live_meter();assert(radio_vu_width==51&&blits==6);
    hub_close();radio_live_meter();assert(blits==6); /* browser behavior unchanged */
    puts("Native actual PCM peak appears without browser; mute, unchanged redraw, stop clear, browser decay exact");
}
