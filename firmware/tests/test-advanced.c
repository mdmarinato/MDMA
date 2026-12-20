/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdio.h>
#include <string.h>
static void bounds(int,int,int,int,const char *);
#define MDMA_TEXT_BOUNDS bounds
static unsigned cc_number,cc_value;
#define MDMA_TEST_CC(n,v) do{cc_number=(n);cc_value=(v);}while(0)
#define main previous_panel_suite
#include "test-panel.c"
#undef main

enum { B_HOME, B_GLO };
#include "../advanced/exit.h"

static unsigned errors, frames, used;
static int help;
static struct {int x,y,end,bottom; const char *text;} runs[150];
static char labels[150][45];
static void bounds(int x,int y,int width,int height,const char *text)
{
    assert(used<150);
    snprintf(labels[used],sizeof labels[used],"%s",text);
    runs[used]=(typeof(runs[0])){x,y,x+width,y+height,labels[used]};
    int outside=x<0 || x+width>240 || y<0 || y+height>240;
    for(unsigned i=0;i<=used;i++){
        typeof(runs[0]) a=runs[i];
        if(i==used?!outside:(a.end<=x || x+width<=a.x || a.bottom<=y || y+height<=a.y))continue;
        if(errors++<30)fprintf(stderr,"page=%u help=%d bank=%u tool=%u (%d %d) %s / %s\n",
                             page,help,knob_bank,lab_tab,x,y,text,i==used?"outside":a.text);
    }
    ++used;
}

static void review(void)
{
    panel_show();
    fm1_ms+=120;
    used=0;help=0;panel_render();assert(used);++frames;
    used=0;help=1;panel_help();assert(used);++frames;
}

static void tour(void)
{
    for(page=PAGE_HOME;page<=PAGE_ADVANCED;++page){
        if(page==PAGE_LAB){
            for(lab_tab=0;lab_tab<=LAB_SYSTEM;++lab_tab){
                for(unsigned i=0;i<(lab_tab==LAB_STUDIO?STUDIO_COUNT/4:1);i++){
                    studio_page=i;
                    system_details=false;
                    review();
                }
                if(lab_tab==LAB_SYSTEM){system_details=true;review();}
            }
            lab_tab=0;
        }else if(page==PAGE_GLO){
            for(global_row=0;global_row<GLO_COUNT;global_row++){
                review();
                if(global_row>=GLO_CREATE && global_row<=GLO_RESET){
                    global_confirmation=global_row+1;review();global_confirmation=0;
                }
            }
            global_row=0;
        }else if(page==PAGE_ADVANCED){
            native_tab=false;
            for(advanced_row=0;advanced_row<ADV_COUNT;advanced_row++){
                review();advanced_confirm=true;review();advanced_confirm=false;
            }
            advanced_row=0;
        }else if(page==PAGE_SEQ){
            for(seq_layer=0;seq_layer<LAYER_COUNT;seq_layer++){
                review();
                if(seq_layer!=4){
                    held_seq_layer=seq_layer;
                    held_seq_step=0;
                    for(step_bank=0;step_bank<3;step_bank++)review();
                    held_seq_step=16;step_bank=0;
                }
            }
            seq_layer=0;
        }else if(page==PAGE_HOME || page==PAGE_STAGE || page==PAGE_MIX){
            for(knob_bank=0;knob_bank<BANK_COUNT;knob_bank++)review();
            knob_bank=0;
        }else review();
    }
    used=0;help=0;draw_bank_picker();++frames;
}

static void switching(void)
{
    page=PAGE_GLO;
    global_row=GLO_ADVANCED;
    queued_city=CITY_COUNT;
    groove_enabled=groove_sounding=0;
    project_mode=live_expand=true;
    groove_autosave_boot();
    press(BTN_SEL);assert(page==PAGE_GLO);
    press(BTN_OCT_UP);
    assert(page==PAGE_ADVANCED && native_tab);
    enc[ENC_SELECT]=-1;panel_scan_knobs();
    press(BTN_OCT_UP);assert(!native_tab);
    for(unsigned i=0;i<ADV_COUNT;i++){
        assert(advanced_row==i);
        press(BTN_SEL);assert(!advanced_confirm && mode_consume()==ADV_COUNT);
        press(BTN_OCT_UP);assert(advanced_confirm && !advanced_block);
        press(BTN_OCT_DOWN);assert(!advanced_confirm && page==PAGE_ADVANCED);
        press(BTN_OCT_UP);
        qa_running=1;
        press(BTN_OCT_UP);assert(!advanced_confirm && advanced_block && mode_consume()==ADV_COUNT);
        qa_running=0;
        qa_save_pending=true;press(BTN_OCT_UP);assert(advanced_block);qa_save_pending=false;
        take_active=true;assert(mode_blocked());take_active=false;
        groove_enabled=3;press(BTN_OCT_UP);assert(advanced_block);groove_enabled=0;
        press(BTN_OCT_UP);press(BTN_OCT_UP);
        assert(mode_consume()==i && mode_consume()==ADV_COUNT);
        enc[ENC_SELECT]=1;panel_scan_knobs();
    }
    mode_request(ADV_BT);mdma_request.page=ADV_WIFI;assert(mode_consume()==ADV_COUNT);
    mode_request(ADV_COUNT);assert(mode_consume()==ADV_COUNT);
    assert(mode_exit(3,100)==EXIT_WAIT && mode_exit(0,300)==EXIT_NONE);
    assert(mode_exit(3,400)==EXIT_WAIT && mode_exit(3,1400)==EXIT_WAIT);
    assert(mode_exit(1,1500)==EXIT_WAIT && mode_exit(0,1510)==EXIT_READY);
    assert(mode_exit(0,1520)==EXIT_NONE);
    ++groove_edits[0].bpm;
    press(BTN_OCT_UP);assert(advanced_block && !advanced_confirm);
    press(BTN_OCT_DOWN);press(BTN_OCT_DOWN);
    unsigned bpm=groove_edits[0].bpm;
    qa_running=1;groove_enabled=3;
    for(unsigned skin=0;skin<2;skin++){
        prisma=skin;
        enc[ENC_SELECT]=1;panel_scan_knobs();
        assert(native_tab && !advanced_block);
        for(unsigned i=0;i<NATIVE_LEGACY;i++){
            assert(native_row==i && !native_view);
            review();
            press(BTN_OCT_UP);
            assert(native_open());
            press(BTN_SEL);assert(native_open());
            if(i==NATIVE_USB){
                int32_t src[64]={2000,-1000};
                const int32_t expect[][2]={{2000,-1000},{500,500},{2000,2000},{-1000,-1000},{-1000,2000},{0,0}};
                for(unsigned j=0;j<USB_ROUTES;j++){
                    const int32_t *out=usb_capture_pair_block(src,j);
                    assert(out[0]==expect[j][0] && out[1]==expect[j][1]);
                    assert(src[0]==2000 && src[1]==-1000);
                }
                enc[ENC_SELECT]=-1;panel_scan_knobs();
                assert(usb_choice==USB_MUTE && usb_route==USB_STEREO);
                press(BTN_OCT_DOWN);press(BTN_OCT_UP);assert(usb_choice==USB_STEREO);
                enc[ENC_SELECT]=-1;panel_scan_knobs();press(BTN_OCT_UP);assert(usb_route==USB_MUTE);
                enc[ENC_SELECT]=1;panel_scan_knobs();press(BTN_OCT_UP);assert(usb_route==USB_STEREO);
            }else if(i==NATIVE_DYNAMICS){
                unsigned before=studio[LIMITER];
                enc[ENC_KNOB4]=before?-1:1;panel_scan_knobs();
                assert(studio[LIMITER]!=before);
                studio[LIMITER]=before;
            }else if(i>=NATIVE_MIX){
                volatile uint8_t *v=native_values();
                unsigned before=v[1];
                int delta=before?-1:1;
                enc[ENC_KNOB2]=delta;panel_scan_knobs();
                assert(v[1]==before+delta);
                if(i==NATIVE_MIDI)assert(cc_number==17 && cc_value==v[1]);
                enc[ENC_KNOB2]=-delta;panel_scan_knobs();
                assert(v[1]==before);
            }
            if(i==NATIVE_PHASE){
                int32_t samples[SCOPE_N*2]={32767,32767};
                samples[8]=32767;samples[9]=-32768;
                scope.count=0;
                scope_capture(samples,SCOPE_N);
                assert(scope.side[0]==0 && scope.mono[0]==32767);
                assert(scope.side[1]==127 && scope.mono[4]==0);
            }
            review();
            if(i==NATIVE_PHASE)assert(!scope.count);
            press(BTN_OCT_DOWN);
            assert(!native_view && native_tab && page==PAGE_ADVANCED);
            assert(mode_consume()==ADV_COUNT && qa_running && groove_enabled==3);
            assert(groove_edits[0].bpm==bpm);
            enc[ENC_SELECT]=1;panel_scan_knobs();
        }
        assert(native_row==NATIVE_LEGACY);review();
    }
}

int main(void)
{
    panel_defaults();groove_publish();
    for(unsigned i=0;i<2;i++){
        prisma=i;
        for(selected_layer=0;selected_layer<LAYER_COUNT;selected_layer++)tour();
    }
    selected_layer=1;
    switching();
    printf("%u panel and help frames, %u text collisions or out-of-bounds runs\n",frames,errors);
    return errors!=0;
}
