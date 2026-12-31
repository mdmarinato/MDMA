/* SPDX-License-Identifier: GPL-3.0-only */
#include "mdma_native_ui.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
int main(void)
{
    NativeRadioUi u={0};
#ifdef MDMA_NATIVE_ONLY_LAB
    assert(!nui_toggle(&u,0,0)&&u.mode==1);
    assert(!nui_toggle(&u,1,1)&&u.mode==1);
    nui_turn(&u,INT_MIN);assert(u.index<NUI_COUNT);
    puts("native-only UI cannot switch to browser");
    return 0;
#endif
    assert(!nui_toggle(&u,1,0)&&!u.mode);
    assert(nui_toggle(&u,0,0)&&u.mode);
    nui_turn(&u,-1);assert(u.index==NUI_COUNT-1);
    nui_turn(&u,1);assert(u.index==0);
    nui_turn(&u,INT_MIN);assert(u.index==0);
    nui_turn(&u,INT_MAX);assert(u.index==NUI_COUNT-1);
    assert(!nui_toggle(&u,0,1)&&u.mode&&u.index==NUI_COUNT-1);
    assert(nui_toggle(&u,0,0)&&!u.mode);
    u.index=255;nui_turn(&u,1);assert(u.index==1%NUI_COUNT);
    puts("native UI mode and wrapped selection: refuses switch while browser/native owns playback");
}
