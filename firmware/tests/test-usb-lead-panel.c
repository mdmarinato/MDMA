// SPDX-License-Identifier: GPL-3.0-only
#define MDMA_CREATIVE_UI_TEST 1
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
    panel_clock(1);
    assert(!ble_clock_leader && !qa_source && !groove_enabled);
    panel_clock(1);assert(qa_source==1);
    panel_clock(1);assert(qa_source==2);
    panel_clock(1);assert(ble_clock_leader && !qa_source && !groove_enabled);
    preferences_apply(&preferences_saved);
    assert(!ble_clock_leader && qa_source==2);
    puts("USB lead: stopped selection and nonpersistent role passed");
}
