/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
/* Half-size splash art and one optional Hub tile. The moving rectangle is
 * painted into the existing LCD canvas; it never allocates another image. */
enum { TYPE_W=96, TYPE_H=56, LOGO_W=120, LOGO_H=90, CUSTOM_H=120 };
typedef struct {
    uint32_t idle,frame;
    int16_t x,y;
    int8_t dx,dy;
    uint8_t tint,corner,width,height;
    bool active;
} ScreenSaver;
static ScreenSaver saver;

#ifdef MDMA_PACKED_SPLASH_LAB
static void saver_layer(const uint8_t *runs,unsigned count,int x,int y,uint16_t accent)
#else
static void saver_layer(const BootRun *runs,unsigned count,int x,int y,uint16_t accent)
#endif
{
    const uint16_t ink[]={0,C_BLACK,RGB(250,248,255),RGB(91,0,241),RGB(48,0,142),accent,
                          saver_color?C_BLACK:RGB(248,19,21)};
#ifdef MDMA_PACKED_SPLASH_LAB
    BootPacked p={runs,runs+count,0,0,0};BootRun r;
    while(boot_next(&p,&r)){
#else
    for(unsigned i=0;i<count;i++){
        BootRun r=runs[i];
#endif
        if(!(r.y&1))continue;
        int left=(r.left+1)/2;
        int end=(r.left+2+(r.packed&31))/2;
        if(end>left)cv_rect(x+left,y+r.y/2,end-left,1,ink[r.packed>>5]);
    }
}

#ifdef MDMA_PACKED_SPLASH_LAB
#define SAVER_LAYER(name,x,y,accent) saver_layer(boot_##name##_packed,sizeof boot_##name##_packed,x,y,accent)
#else
#define SAVER_LAYER(name,x,y,accent) saver_layer(boot_##name,sizeof boot_##name/sizeof *boot_##name,x,y,accent)
#endif
static void saver_photo(const uint8_t *photo,unsigned x,unsigned y)
{
    for(unsigned row=0;row<BG_SIDE;row++){
        uint16_t *top=cv_px+(y+2*row)*cv_w+x;
        uint16_t *bottom=top+cv_w;
        for(unsigned col=0;col<BG_SIDE;col++){
            unsigned p=*photo++;
            uint16_t colour=((p>>5)<<11)|(((p>>2)&7)<<6)|((p&3)*2);
            uint16_t pixel=(uint16_t)((colour>>8)|(colour<<8));
            top[2*col]=top[2*col+1]=bottom[2*col]=bottom[2*col+1]=pixel;
        }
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
    const uint8_t *photo=0;
#if MDMA_NETWORK
    if(saver_style==SAVER_CUSTOM)photo=hub_saver_background();
#endif
    const bool logo=saver_style==SAVER_LOGO;
    const int width=photo || logo?LOGO_W:TYPE_W;
    const int height=photo?CUSTOM_H:logo?LOGO_H:TYPE_H;
    int ox,oy;
    if(!saver.active || saver.width!=width || saver.height!=height){
        if(!saver.active && !preview && now-saver.idle<60000u*idle_minutes[saver_time])return false;
        saver.active=true;
        saver.width=width;saver.height=height;
        saver.x=ox=(240-width)/2;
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
        bool edge=saver_axis(&saver.x,&saver.dx,speed,240-width);
        bool floor=saver_axis(&saver.y,&saver.dy,speed,240-height);
        if(edge && floor)saver.corner=4;
        if(edge || floor)
            saver.tint=(saver.tint+1+(now>>2)%(PALETTE_COUNT-1))%PALETTE_COUNT;
    }
    saver.frame=now;
    int left=ox<saver.x?ox:saver.x,top=oy<saver.y?oy:saver.y;
    int x=saver.x-left,y=saver.y-top;
    cv_begin(width+x+ox-left,height+y+oy-top,C_BLACK);
    uint16_t accent=!saver_color?RGB(255,246,0):
                    saver_color==1?panel_city_colour(active_city):palettes[saver.tint].accent;
    if(saver.corner){accent=C_WHITE;--saver.corner;}
    if(photo){
        saver_photo(photo,x,y);
        y+=(CUSTOM_H-LOGO_H)/2;
    }else if(logo)SAVER_LAYER(ink,x,y,accent);
    else{x-=16;y-=25;} /* Keep the original TYPE artwork crop and movement. */
    SAVER_LAYER(title,x,y,accent);
    SAVER_LAYER(band,x,y,accent);
    cv_blit(left,top);
    return true;
}

#undef SAVER_LAYER
