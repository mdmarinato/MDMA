/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "mdma_preferences.h"
#include "mdma_palette.h"

static GlobalPreferences preferences_saved,preferences_seen;
static unsigned display_seen;
static bool preferences_pending;

static GlobalPreferences preferences_current(void)
{
#if MDMA_BLE_INTEROP_LAB || MDMA_USB_LEAD_LAB
    GlobalPreferences p={panel_skin,palette_override,record_monitor,(qa_source==3 || ble_clock_leader)?preferences_saved.clock:qa_source,
#else
    GlobalPreferences p={panel_skin,palette_override,record_monitor,qa_source,
#endif
                         global_swing,global_release,preferences_saved.bass,preferences_saved.lead,{0}};
    memcpy(p.cc,learned_cc,sizeof p.cc);
    return p;
}

static bool preferences_valid(const GlobalPreferences *p)
{
    if(p->skin>=SKIN_COUNT || p->color>PALETTE_COUNT || p->monitor>1 || p->clock>2 ||
       p->swing>40 || p->release>1 || p->bass>1 || p->lead>1)return false;
    for(unsigned i=0;i<sizeof p->cc;i++)if(p->cc[i]>128)return false;
    return true;
}

static void preferences_apply(const GlobalPreferences *p)
{
    panel_skin=p->skin;
    palette_override=p->color;
    record_monitor=p->monitor;
    qa_source=p->clock;
#if MDMA_BLE_INTEROP_LAB || MDMA_USB_LEAD_LAB
    ble_clock_leader=0;
#endif
    /* Preserve these legacy values for downgrade; cities now own live tempo. */
    global_swing=p->swing;
    global_release=p->release;
    /* Reserved for downgrade compatibility; city records own the live modes. */
    preferences_saved.bass=p->bass;
    preferences_saved.lead=p->lead;
    memcpy(learned_cc,p->cc,sizeof p->cc);
    groove_publish();
}

static void preferences_restore(const GlobalPreferences *p,int display)
{
    if(display<0 || !preferences_valid(p))display=-1;
    else preferences_apply(p);
    display_load(display);
    preferences_saved=preferences_seen=preferences_current();
    display_seen=display_saved;
    preferences_pending=false;
}

static bool preferences_dirty(unsigned now)
{
    GlobalPreferences p=preferences_current();
    unsigned value=display_options();
    if(value!=display_seen || memcmp(&preferences_seen,&p,sizeof p)){
        display_seen=value;
        preferences_seen=p;
        display_changed=now;
        display_error=false;
    }
    preferences_pending=value!=display_saved || memcmp(&preferences_saved,&p,sizeof p);
    return preferences_pending && !display_error && now-display_changed>=1000u;
}
