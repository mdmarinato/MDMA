/* SPDX-License-Identifier: GPL-3.0-only
 * Local radio panel contract; no credentials, URL, root, network or
 * hardware qualification arguments are accepted from panel controls. */
#pragma once
#include <stdint.h>
enum { NSD_IDLE,NSD_ROUTE,NSD_HANDSHAKE,NSD_HTTP,NSD_BUFFER,NSD_PCM,NSD_DRAIN,NSD_DONE,NSD_FAILED };
#ifdef MDMA_NATIVE_ISOLATED_BENCH
enum { NUI_COUNT=1 };
#else
enum { NUI_COUNT=8 };
#endif
typedef struct {uint8_t mode,index;} NativeRadioUi;
static inline int nui_toggle(NativeRadioUi *u,int browser,int playing)
{
#ifdef MDMA_NATIVE_ONLY_LAB
    (void)browser;(void)playing;u->mode=1;return 0;
#else
    if(browser||playing)return 0;
    u->mode=!u->mode;return 1;
#endif
}
static inline void nui_turn(NativeRadioUi *u,int delta)
{
    int index=u->index<NUI_COUNT?u->index:0;
    u->index=(uint8_t)((index+delta%NUI_COUNT+NUI_COUNT)%NUI_COUNT);
}
#ifdef MDMA_NATIVE_UI_LAB
int mdma_native_ui_ready(void),mdma_native_ui_running(void),mdma_native_ui_select(unsigned choice);
int mdma_native_ui_capture_ready(void);
int mdma_native_ui_retry_on(void),mdma_native_ui_retry_pending(void),mdma_native_ui_stop(void);
void mdma_native_ui_retry_toggle(void);
unsigned mdma_native_ui_phase(void),mdma_native_ui_choice_at(unsigned index),mdma_native_ui_current(void);
const char *mdma_native_lab_label(unsigned choice),*mdma_native_ui_reason(void);
uint32_t mdma_native_lab_epoch(void);
int mdma_native_lab_stop(uint32_t epoch);
#endif
