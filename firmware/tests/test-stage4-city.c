/* SPDX-License-Identifier: GPL-3.0-only */
/* Additional cross-contract test. Host synth plus panel's mock Sample/Vocal. */
#define MDMA_CREATIVE_UI_TEST 1
#define main panel_suite
#include "test-panel.c"
#undef main

int main(void)
{
    panel_defaults();memset(flash,255,sizeof flash);
    save_probe_boot();groove_autosave_boot();
    active_city=playing_city=0;queued_city=CITY_COUNT;page=PAGE_HOME;
    panel_reset_city(0);panel_reset_city(1);
    groove_edits[0].bpm=100;groove_edits[1].bpm=150;
    city_swing[0]=0;city_swing[1]=20;
    strcpy(vocal_text,"CITY A");vocal_compile(vocal_text);vocal_mode=VOCAL_LOOP;
    vocal_steps=3;sample_pattern.hits=7;creative_set(CREATIVE_MIX,77);
    creative_mock_ready=true;creative_mock_state=CREATIVE_LOOP;
    /* Same-layer local and MIDI held owners, then a lead owner. */
    key_press(1,1,48,200);
    key_press(midi_key_id(2,48),1,48,300);
    key_press(midi_key_id(18,60),3,60,400);
    groove_enabled=GROOVE_DRUMS;qa_source=0;qa_running=0;
    groove_step=groove_remaining=0;groove_publish();
    const unsigned before=erases;
    panel_turn_city(-1);
    assert(active_city==0 && queued_city==1);
    int32_t frame[2]={0};
    groove_audio(frame,1,false);
    assert(playing_city==1 && active_city==0);
    assert(groove_remaining==661500u/150u+(661500u/150u)/5u-1);
    assert(key_used==3 && key_gate[1]==300 && key_gate[3]==400);
    panel_city_poll();
    assert(active_city==1 && queued_city==CITY_COUNT);
    assert(key_used==3 && key_gate[1]==300 && key_gate[3]==400);
    assert(creative_ready()); /* cached take is still available */
    assert(!strcmp(vocal_text,VOCAL_DEFAULT_TEXT));
    key_release(midi_key_id(2,48));assert(key_gate[1]==200);
    key_release(1);assert(!key_gate[1] && key_gate[3]==400);
    key_release(midi_key_id(18,60));assert(!key_gate[3] && !key_used);
    city_select(0,false);
    assert(!strcmp(vocal_text,"CITY A") && vocal_mode==VOCAL_LOOP && vocal_steps==3);
    assert(creative_ready() && sample_pattern.hits==7 && creative_get(CREATIVE_MIX)==77);
    assert(groove_edits[0].bpm==100 && groove_edits[1].bpm==150 && erases==before);
    puts("Queued CITY switch: held owners, independent note releases, downbeat/swing, Sample take availability, Vocal/session controls and no erase passed.");
}
