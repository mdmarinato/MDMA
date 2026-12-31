/* SPDX-License-Identifier: GPL-3.0-only
 * Exercise actual boot drawing calls, not alternative render math.
 * Host trace contains only geometry/color of the project's existing art. */
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <assert.h>
#define RGB(r,g,b) ((((r)>>3)<<11)|(((g)>>2)<<5)|((b)>>3))
#define C_BLACK 0
#define C_WHITE 65535
#define MDMA_BAND_ROWS 40
static int cv_oy;
static unsigned cv_h;
static uint16_t cv_px[240*40];
static void cv_rect(int x,int y,int w,int h,uint16_t color)
{
    int32_t call[]={x,y,w,h,color};
    assert(fwrite(call,sizeof call,1,stdout)==1);
}
static void cv_begin(int w,int h,uint16_t color){(void)w;(void)color;cv_h=h>40?40:(unsigned)h;}
static void lcd_blit(int x,int y,int w,int h,const uint16_t *p){(void)x;(void)y;(void)w;(void)h;(void)p;}
#include "mdma_splash.c"
int main(void){for(unsigned i=0;i<10;i++)assert(boot_display(i*60));assert(!boot_display(1200));return 0;}
