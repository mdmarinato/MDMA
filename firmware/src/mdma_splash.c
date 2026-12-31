/* SPDX-License-Identifier: GPL-3.0-only */
#include "mdma_splash_runs.h"
#include "mdma_splash.h"

#ifdef MDMA_PACKED_SPLASH_LAB
static void boot_print(const uint8_t *runs,unsigned count,int zoom,int dx,int dy)
#else
static void boot_print(const BootRun *runs,unsigned count,int zoom,int dx,int dy)
#endif
{
    static const uint16_t palette[]={0,C_BLACK,RGB(250,248,255),RGB(91,0,241),
                                     RGB(48,0,142),RGB(255,246,0),RGB(248,19,21)};
#ifdef MDMA_PACKED_SPLASH_LAB
    BootPacked p={runs,runs+count,0,0,0};BootRun r;
    while(boot_next(&p,&r)){
#else
    for(unsigned i=0;i<count;i++){
        const BootRun r=runs[i];
#endif
        const int right=r.left+1+(r.packed&31);
        int x=120+dx+(((int)r.left-120)*zoom>>8);
        int end=120+dx+((right-120)*zoom>>8);
        int y=94+dy+(((int)r.y-94)*zoom>>8);
        int bottom=94+dy+(((int)r.y-93)*zoom>>8);
        if(end>x && bottom>y)cv_rect(x,y,end-x,bottom-y,palette[r.packed>>5]);
    }
}

#ifdef MDMA_PACKED_SPLASH_LAB
#define PRINT_LAYER(name,z,x,y) boot_print(boot_##name##_packed,sizeof boot_##name##_packed,z,x,y)
#else
#define PRINT_LAYER(name,z,x,y) boot_print(boot_##name,sizeof boot_##name/sizeof(BootRun),z,x,y)
#endif
static void boot_draw_band(unsigned step)
{
    static const int splash[]={66,156,225,267,256};
    static const int stamp[]={326,274,242,256};
    static const int slide[]={130,53,8,-4,0};

    PRINT_LAYER(ink,splash[step<4?step:4],0,0);
    if(step>=2)PRINT_LAYER(title,stamp[step<5?step-2:3],0,step==2?-16:0);
    if(step>=4)PRINT_LAYER(band,256,slide[step<8?step-4:4],0);
    if(step>=7){
        int width=step==7?72:step==8?154:216;
        PRINT_LAYER(credit,256,0,step==7?3:0);
        cv_rect(120-width/2,201,width,2,C_WHITE);
    }
    if(step>=9)PRINT_LAYER(motto,256,0,0);
}

static void boot_draw(unsigned step)
{
    for(unsigned y=0;y<240;y+=MDMA_BAND_ROWS){
        cv_begin(240,240-y,C_BLACK);
        cv_oy=-(int)y;
        boot_draw_band(step);
        cv_oy=0;
        for(unsigned row=0;row<cv_h;row+=40)lcd_blit(0,y+row,240,40,cv_px+240*row);
    }
}
#undef PRINT_LAYER

/* Only replace the idle display. Input, MIDI and audio keep their usual paths. */
static bool boot_display(uint32_t elapsed)
{
    static unsigned previous=~0u;
    if(elapsed>=1200u)return false;
    const unsigned step=elapsed>=540u?9u:elapsed/60u;
    if(step!=previous){
        boot_draw(step);
        previous=step;
    }
    return true;
}
