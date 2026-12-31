// SPDX-License-Identifier: GPL-3.0-only
#define MDMA_CREATIVE_UI_TEST 1
#define MDMA_VOLUME_HOST_TEST 1
#include <stdint.h>
static unsigned sent,channel,volume;
static void usb_clock_volume(unsigned layer,uint8_t level)
{++sent;channel=layer;volume=level;}
#define main panel_suite
#include "test-panel.c"
#undef main
int main(void)
{
    panel_defaults();groove_publish();
    preferences_saved.clock=2;
    qa_source=0;groove_enabled=GROOVE_DRUMS;
    panel_clock(-1);
    assert(!ble_clock_leader && !strcmp(panel_event,"STOP BEFORE USB LEAD"));
    groove_enabled=0;panel_clock(-1);
    assert(ble_clock_leader && !qa_source && !groove_enabled && preferences_current().clock==2);
    page=PAGE_HOME;knob_bank=BANK_MIX;selected_layer=3;
    panel_mix[active_city][3][MIX_VOL]=64;
    enc[ENC_KNOB1]=1;panel_scan_knobs();
    assert(sent==1 && channel==3 && volume==panel_mix[active_city][3][MIX_VOL]);
    panel_mix[active_city][3][MIX_VOL]=127;
    enc[ENC_KNOB1]=1;panel_scan_knobs();assert(sent==1);
    /* A level increase also arms the layer. Stop it before changing role. */
    panel_set_layers(0);
    panel_clock(1);
    enc[ENC_KNOB1]=-1;panel_scan_knobs();assert(sent==1);
    assert(!ble_clock_leader && !qa_source && !groove_enabled);
    panel_clock(1);assert(qa_source==1);
    panel_clock(1);assert(qa_source==2);
    panel_clock(1);assert(ble_clock_leader && !qa_source && !groove_enabled);
    preferences_apply(&preferences_saved);
    assert(!ble_clock_leader && qa_source==2);
    puts("USB lead: stopped selection and nonpersistent role passed");
}
