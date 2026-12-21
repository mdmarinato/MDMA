/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
/* Half-scale ink from the original title and FIRMWARE banner. The visible
 * source rectangle is [32,224) x [51,163). No additional frame buffer. */
enum { LOGO_W=96, LOGO_H=56 };
typedef struct {
    uint32_t idle,frame;
    int16_t x,y;
    int8_t dx,dy;
    uint8_t tint,corner;
    bool active;
} ScreenSaver;
static ScreenSaver saver;

static void saver_layer(const BootRun *runs,unsigned count,int x,int y,uint16_t accent)
{
    const uint16_t ink[]={0,C_BLACK,C_WHITE,RGB(91,0,241),RGB(48,0,142),accent,
                          saver_color?C_BLACK:RGB(248,19,21)};
    for(unsigned i=0;i<count;i++){
        BootRun r=runs[i];
        if(!(r.y&1))continue;
        int left=(r.left-32+1)/2;
        int end=(r.left-32+2+(r.packed&31))/2;
        if(end>left)cv_rect(x+left,y+(r.y-51)/2,end-left,1,ink[r.packed>>5]);
    }
}

static bool saver_axis(int16_t *at,int8_t *dir,int speed,int max)
{
    int next=*at+*dir*speed;
    if(next>0 && next<max){*at=next;return false;}
    *at=next<=0?0:max;
    *dir=-*dir;
    return true;
}

static bool saver_poll(uint32_t now,bool busy)
{
    /* Wait until the key that launched a manual preview is released.
     * Never disable the automatic timer as a side effect. */
    static bool preview;
    if(saver_requested && !busy){
        saver_requested=false;
        preview=true;
    }
    if(busy || (!saver_on && !preview)){
        preview=false;
        if(saver.active)panel_show();
        saver.idle=now;
        saver.active=false;
        return false;
    }
    int ox,oy;
    if(!saver.active){
        if(!preview && now-saver.idle<60000u*idle_minutes[saver_time])return false;
        saver.active=true;
        saver.x=ox=(240-LOGO_W)/2;
        /* Launch on the same diagonal so a true corner is reachable
         * at every speed even with integer pixels and edge clamping. */
        saver.y=oy=saver.x;
        saver.dx=saver.dy=1;
        saver.corner=0;
        saver.tint=now%PALETTE_COUNT;
        cv_begin(240,40,C_BLACK);
        for(int y=0;y<240;y+=40)lcd_blit(0,y,240,40,cv_px);
    }else{
        if(now-saver.frame<60u)return true;
        ox=saver.x;oy=saver.y;
        int speed=1+saver_speed;
        bool edge=saver_axis(&saver.x,&saver.dx,speed,240-LOGO_W);
        bool floor=saver_axis(&saver.y,&saver.dy,speed,240-LOGO_H);
        if(edge && floor)saver.corner=4;
        if(edge || floor)
            saver.tint=(saver.tint+1+(now>>2)%(PALETTE_COUNT-1))%PALETTE_COUNT;
    }
    saver.frame=now;
    int left=ox<saver.x?ox:saver.x,top=oy<saver.y?oy:saver.y;
    int x=saver.x-left,y=saver.y-top;
    cv_begin(LOGO_W+x+ox-left,LOGO_H+y+oy-top,C_BLACK);
    uint16_t accent=!saver_color?RGB(255,246,0):
                    saver_color==1?panel_city_colour(active_city):palettes[saver.tint].accent;
    if(saver.corner){accent=C_WHITE;--saver.corner;}
    saver_layer(boot_title,sizeof boot_title/sizeof *boot_title,x,y,accent);
    saver_layer(boot_band,sizeof boot_band/sizeof *boot_band,x,y,accent);
    cv_blit(left,top);
    return true;
}
