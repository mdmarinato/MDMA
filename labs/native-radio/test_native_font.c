/* SPDX-License-Identifier: GPL-3.0-only
 * Run the exact pinned renderer, not a parallel model. LCD stubs never use
 * a device; each deterministic canvas is streamed for byte-wise comparison. */
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
static void lcd_sync(void){}
static void lcd_blit(uint32_t x,uint32_t y,uint32_t w,uint32_t h,const uint16_t *p)
{(void)x;(void)y;(void)w;(void)h;(void)p;}
#include "gfx.c"
int main(void)
{
    const uint16_t colors[]={0xffff,0x8637,0x0000};
    const felucca_font_t *fonts[]={&FONT_S,&FONT_L};
    for(unsigned f=0;f<2;f++)
        for(unsigned code=1;code<256;code++)
            for(unsigned k=0;k<3;k++){
                const char s[]={(char)code,0};
                cv_oy=(int32_t)k-1;
                cv_begin(28,36,0x2451);
                int32_t end=cv_text(k==0?-2:k==1?7:23,k==2?-3:2,fonts[f],s,colors[k]);
                int32_t width=text_w(fonts[f],s);
                assert(fwrite(&end,sizeof end,1,stdout)==1);
                assert(fwrite(&width,sizeof width,1,stdout)==1);
                assert(fwrite(cv_px,sizeof *cv_px,cv_w*cv_h,stdout)==cv_w*cv_h);
            }
    cv_oy=0;
    for(unsigned f=0;f<2;f++)for(unsigned align=0;align<3;align++){
        cv_begin(240,32,0x1243);
        draw_text_box(0,0,240,fonts[f],"FM-1 USB RESCUE / CERT: 0129",0x93ff,align);
        assert(fwrite(cv_px,sizeof *cv_px,cv_w*cv_h,stdout)==cv_w*cv_h);
    }
    return ferror(stdout)!=0;
}
