/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
/* One compact value, with a version marker in the Advanced A/B header.
 * Unwritten media and invalid choices keep the spoken default. */
static bool saver_requested;
static bool silent_startup,display_error,saver_on=true;
#include "mdma_preferences.h"
enum { SAVER_TYPE,SAVER_LOGO,SAVER_CUSTOM,SAVER_STYLES };
enum { WALL_DARK,WALL_LIGHT,WALL_CUSTOM,WALL_STYLES };
static uint8_t saver_time=2,saver_speed=1,saver_color=2,saver_style=SAVER_TYPE,wallpaper_style=WALL_DARK;
static uint16_t display_saved;
static uint32_t display_changed;
static const uint8_t idle_minutes[]={1,3,5,10,15};

static uint16_t display_options(void)
{
    return silent_startup | saver_on<<1 | saver_time<<2 | saver_speed<<5 | saver_color<<7 | saver_style<<9 | wallpaper_style<<11;
}

static void display_load(int value)
{
    display_error=value<0;
    if(value<0 || value>(int)MDMA_DISPLAY_VALUE_MASK || ((value>>2)&7)>4 || ((value>>5)&3)>2 || ((value>>7)&3)>2 || ((value>>9)&3)>=SAVER_STYLES || ((value>>11)&3)>=WALL_STYLES)
        value=2 | 2<<2 | 1<<5 | 2<<7;
    silent_startup=value&1;
    saver_on=(value>>1)&1;
    saver_time=(value>>2)&7;
    saver_speed=(value>>5)&3;
    saver_color=(value>>7)&3;
    saver_style=(value>>9)&3;
    wallpaper_style=(value>>11)&3;
    display_saved=display_options();
}
