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
            for(native_row=0;native_row<NATIVE_COUNT;native_row++){
                native_view=false;review();native_view=true;review();
            }
            native_view=false;native_row=0;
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
    assert(page==PAGE_ADVANCED);
    ++groove_edits[0].bpm;
    unsigned bpm=groove_edits[0].bpm;
    qa_running=1;groove_enabled=3;
    for(unsigned skin=0;skin<2;skin++){
        prisma=skin;
        native_row=0;
        for(unsigned i=0;i<NATIVE_FILES;i++){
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
            assert(!native_view &&  page==PAGE_ADVANCED);
            assert(qa_running && groove_enabled==3);
            assert(groove_edits[0].bpm==bpm);
            enc[ENC_SELECT]=1;panel_scan_knobs();
        }
        assert(native_row==NATIVE_FILES);review();
        press(BTN_OCT_UP);assert(native_open() && qa_running && groove_enabled==3);
        press(BTN_OCT_DOWN);assert(qa_running && groove_enabled==3);
        qa_ready_mask=3;
        press(BTN_OCT_UP);press(BTN_OCT_UP);
        assert(!qa_running && !groove_enabled && native_open() && before_break==3);
        assert(groove_edits[0].bpm==bpm);
        press(BTN_OCT_DOWN);panel_all_layers();qa_running=1;groove_enabled=3;
        enc[ENC_SELECT]=1;panel_scan_knobs();
        assert(native_row==NATIVE_WIFI);
        press(BTN_OCT_UP);press(BTN_SEL);
        assert(scan.state==SCAN_IDLE && qa_running && groove_enabled==3);
        press(BTN_OCT_UP);
        assert(scan.state==SCAN_IDLE && !qa_running && !groove_enabled);
        safe_boot=true;press(BTN_OCT_UP);assert(scan.state==SCAN_IDLE);safe_boot=false;
        press(BTN_OCT_UP);assert(scan.state==SCAN_ACTIVE);review();
        press(BTN_OCT_DOWN);assert(scan.state==SCAN_IDLE && native_open());
        press(BTN_OCT_UP);scan_tick(false);assert(scan.state==SCAN_IDLE);
        fm1_ms=0xffffffc0u;
        press(BTN_OCT_UP);
        uint8_t beacon[73]={ [0]=0x80,[37]=32,[70]=3,[71]=1,[72]=1 };
        memset(beacon+38,'W',32);
        for(unsigned n=0;n<70;n++)scan_beacon(beacon,n,-50);
        beacon[72]=2;scan_beacon(beacon,sizeof beacon,-50);
        beacon[72]=1;beacon[38]=0;scan_beacon(beacon,sizeof beacon,-50);
        assert(scan.count==0);
        for(unsigned i=0;i<16;i++){
            beacon[38]='A'+i;
            scan_beacon(beacon,sizeof beacon,-80+i);
        }
        assert(scan.count==12 && scan.list[0].ssid[0]=='P');
        beacon[38]='E';scan_beacon(beacon,sizeof beacon,-20);scan_beacon(beacon,sizeof beacon,-90);
        assert(scan.count==12 && scan.list[0].signal==-20 && scan.list[1].ssid[0]=='P');
        for(unsigned i=1;i<=13;i++){
            assert(scan.state==SCAN_ACTIVE && scan.channel==i);
            fm1_ms+=180;scan_tick(true);
        }
        assert(scan.state==SCAN_DONE);review();
        enc[ENC_SELECT]=-1;panel_scan_knobs();assert(scan.index==11);review();
        press(BTN_OCT_DOWN);assert(!native_view && native_row==NATIVE_WIFI);
        assert(groove_edits[0].bpm==bpm);
        panel_all_layers();qa_running=1;groove_enabled=3;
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
