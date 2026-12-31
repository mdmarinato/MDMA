/* SPDX-License-Identifier: GPL-3.0-only */
/* Shared local radio meter; native UI selects its exclusive owner. */
enum { RADIO_VU_X=135,RADIO_VU_W=55,RADIO_VU_H=6 };
static unsigned radio_vu_width;
static int radio_vu_y;

static unsigned radio_meter_width(void)
{
#ifdef MDMA_NATIVE_UI_LAB
    if(!(native_radio_ui.mode?mdma_native_ui_running():hub_active())||!mdma_radio_level)return 0;
#else
    if(!hub_active() || !mdma_radio_level)return 0;
#endif
    unsigned width=mdma_radio_peak*RADIO_VU_W/16384u;
    return width>RADIO_VU_W?RADIO_VU_W:width;
}

static uint16_t radio_meter_ink(uint16_t ink)
{
    return panel_skin==SKIN_CLASSIC?C_WHITE:ink;
}

static void radio_live_meter(void)
{
#ifdef MDMA_NATIVE_UI_LAB
    int native=native_radio_ui.mode;
    if(radio_screen||(!native&&!hub_active()))return;
#else
    if(radio_screen || !hub_active())return;
#endif
    unsigned next=radio_meter_width();
#ifdef MDMA_NATIVE_UI_LAB
    if(mdma_radio_level && next+4<radio_vu_width &&
       (!native||mdma_native_ui_running()))next=radio_vu_width-4;
#else
    if(mdma_radio_level && next+4<radio_vu_width)next=radio_vu_width-4;
#endif
    if(next==radio_vu_width)return;
    radio_vu_width=next;
    cv_begin(RADIO_VU_W,RADIO_VU_H,PANEL_DIM);
    if(next)cv_rect(0,0,next,RADIO_VU_H,radio_meter_ink(panel_city_colour(active_city)));
    panel_blit(RADIO_VU_X,radio_vu_y);
}

static void radio_level_line(int y,uint16_t ink)
{
    char level[5];
    panel_uint(level,mdma_radio_level);
    unsigned n=panel_text_length(level);
    level[n]='%';level[n+1]=0;
    panel_text(15,y,1,ink,ALIGN_LEFT,"KNOB1  RADIO VOLUME");
    radio_vu_width=radio_meter_width();
    radio_vu_y=y-6;
    cv_rect(RADIO_VU_X,radio_vu_y,RADIO_VU_W,RADIO_VU_H,PANEL_DIM);
    if(radio_vu_width)cv_rect(RADIO_VU_X,radio_vu_y,radio_vu_width,RADIO_VU_H,radio_meter_ink(ink));
    panel_text(225,y,1,C_WHITE,ALIGN_RIGHT,level);
}
