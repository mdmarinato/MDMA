/* SPDX-License-Identifier: GPL-3.0-only */
static void panel_reset_city(unsigned city)
{
    memset((void*)scene_fx[city],0,sizeof scene_fx[city]);
    memset(&sessions[city],0,sizeof sessions[city]);
    if(city==active_city)session_recall(city);
    const CityRecipe *recipe = city_get_recipe(city);
    static const uint8_t factory_swing[] = {10,14,12};
    groove_edits[city] = (GrooveEdit){recipe ? recipe->bpm : 132, 0, 0, 80, 80, 50, LEAD_CUTOFF_DEFAULT};
    city_tonic[city] = recipe ? recipe->tonic : 0;
    city_major[city] = 0;
    city_swing[city] = recipe ? recipe->swing : factory_swing[city < FACTORY_COUNT ? city : 0];
    city_bass_alien[city] = city_lead_alien[city] = 0;
    tempo_manual[city] = 0;
    ++edit_generation;
    for(unsigned j=0;j<LIVE_CAP;++j)
        if(step_shapes[j].key && record_city(step_shapes[j].key)==city)step_shapes[j]=(StepShape){0};
    city_ghost_grid[city]=1;
    city_lead_home[city] = 0;
    if (recipe)
        for (unsigned i = 0; i < LEAD_EDIT_COUNT; ++i)
            city_lead_home[city] |= ((uint32_t)recipe->lead_edits[i] & 63u) << (i * 6u);
    city_lead_borrowed[city] = city_lead_home[city];
    city_ghost_time_q12[city] = 0;
    city_ghost_offset[city] = 0;
    for (unsigned layer = 0; layer < LAYER_COUNT; ++layer) {
        city_voice_edit[city][layer]=recipe?city_timbres[city_pattern_bank(city)].edits[layer]:0;
        layer_origin[city][layer] = (uint8_t)city;
        layer_variation[city][layer] = 0;
        panel_mix[city][layer][MIX_VOL] = 102;
        for (unsigned control = MIX_PAN; control < MIX_CONTROLS; ++control)
            panel_mix[city][layer][control] = 64;
    }
    memset(panel_eq[city],EQ_FLAT,sizeof panel_eq[city]);
    memset(panel_fx[city], 0, sizeof panel_fx[city]);
    for (unsigned slot = 0; slot < 32; ++slot) {
        panel_kick[city][slot] = 0;
        for (unsigned lane = 0; lane < 5; ++lane) panel_drum[city][lane][slot] = 0;
    }
}

static void panel_quiet_city_change(void)
{
    queued_city = CITY_COUNT;
    qa_running = 0;
    panel_set_layers(0);
}

static void panel_create_city(void)
{
    if (city_count >= CITY_COUNT) return;
    const unsigned city = city_count;
    unsigned recipe = (fm1_ticks() ^ fm1_ms) % RECIPE_COUNT + 1u;
    for (;;) {
        bool used = false;
        for (unsigned i = FACTORY_COUNT; i < city_count; ++i) used |= city_recipe[i] == recipe;
        if (!used) break;
        recipe = recipe % RECIPE_COUNT + 1u;
    }
    panel_quiet_city_change();
    city_recipe[city] = (uint8_t)recipe;
    panel_reset_city(city);
    for(unsigned l=0;l<LAYER_COUNT;l++)
        layer_variation[city][l]=(uint8_t)(1+(recipe*5+l*3+recipe/(l+1))%7);
    ++city_count;
    city_select(city, false);
    ++lead_recall_serial;
}

static void panel_delete_city(void)
{
    if (active_city < FACTORY_COUNT) return;
    panel_quiet_city_change();
    /* Synchronous foreground operation. Reuse the expanded project buffer. */
    uint8_t *state=project_work;
    capture_project(state);
    const unsigned removed = active_city;
    const unsigned remaining = city_count - 1u;
    state[4] = 0;
    state[5] = (uint8_t)remaining;
    for (unsigned city = removed; city < remaining; ++city) {
        uint8_t *row = state + 8u + city * GROOVE_CITY_BYTES;
        memcpy(row, row + GROOVE_CITY_BYTES, GROOVE_CITY_BYTES);
    }
    for (unsigned city = 0; city < remaining; ++city) {
        uint8_t *row = state + 8u + city * GROOVE_CITY_BYTES;
        for (unsigned layer = 0; layer < LAYER_COUNT; ++layer) {
            const unsigned origin = row[105 + layer]&15;
            row[105 + layer] = (row[105+layer]&0xf0) | (uint8_t)(origin == removed ? city : origin > removed ? origin - 1u : origin);
        }
    }
    for(unsigned i=0;i<LIVE_CAP;++i){
        StepShape v=step_shapes[i];
        unsigned city=record_city(v.key);
        if(v.key && city==removed)v=(StepShape){0};
        else if(v.key && city>removed)v.key-=3072;
        memcpy(state+SHAPE_START+i*6,&v,6);
    }
    if(groove_decode(state,GROOVE_RECORD,true)){
        memcpy(step_shapes,state+SHAPE_START,sizeof step_shapes);
        for(unsigned i=removed;i<remaining;i++)sessions[i]=sessions[i+1];
        for(unsigned i=removed;i<remaining;i++)
            memcpy((void*)scene_fx[i],(const void*)scene_fx[i+1],sizeof scene_fx[i]);
        memset((void*)scene_fx[remaining],0,sizeof scene_fx[remaining]);
        memset(&sessions[remaining],0,sizeof sessions[remaining]);
    }
}

static void panel_factory_reset(void)
{
    panel_quiet_city_change();
    /* The single session clip is not city storage. Either reset clears
     * that clip without touching the global Radio input. */
    creative_action(CREATIVE_CLEAR);
    sample_focus=false;
    if (reset_all_cities) {
        /* Single-city reset keeps the currently selected skin.
         * Save it via the normal global preferences path. */
        panel_skin=SKIN_FRACTAL;
        mdma_session_muted=false;
        /* There are no other city edits left to protect. A format change
         * still needs an explicit full save, even after a city reset. */
        if(autosave_suspended==AUTO_CITY_ONLY)autosave_suspended=AUTO_ON;
        autosave_quiet_at=fm1_ms;
        autosave_serial=audio_activity_serial;
        autosave_done_check=false;
        save_current_city=false;
        /* Removed cities must leave no persistent or session-only step keys. */
        memset(step_shapes, 0, sizeof step_shapes);
        draft.ready = draft.preview = false;
        memset((void*)scene_fx,0,sizeof scene_fx);
        memset(sessions,0,sizeof sessions);
        memset(vocal_clipboard,0,sizeof vocal_clipboard);
        active_city = 0;
        city_count = FACTORY_COUNT;
        for (unsigned city = 0; city < FACTORY_COUNT; ++city) panel_reset_city(city);
    } else {
        panel_reset_city(active_city);
    }
    lead_cutoff_turn(LEAD_CUTOFF_DEFAULT - lead_cutoff_position);
    groove_tone = groove_edits[active_city].tone;
    groove_publish();
    panel_publish();
    ++lead_recall_serial;
}


/* A confirmed factory reset owns the transport until reboot. Let the
 * radio state machines close in the foreground before accessing flash. */
#ifdef MDMA_TARGET
static bool factory_reset_pending;
static uint32_t factory_reset_at;

static void panel_factory_user_reset(void)
{
    if(safe_boot || !flash_ok){panel_feedback("STORAGE UNAVAILABLE");return;}
    if(qa_save_pending || mdma_store_pending(&groove_store)){
        panel_feedback("WAIT FOR SAVE");return;
    }
    arp_resume_voice=arp_sample_hit=vocal_arp_held=false;arp_resume_sample=0;
    factory_reset_pending=true;
    factory_reset_at=fm1_ms;
    panel_quiet_city_change();
    voice.gate=false;
    vocal_beat_on=false;
    vocal_send(SAY_STOP,0);
    creative_action(CREATIVE_LIVE);
    arp_on=false;arp_keys=0;
    take_active=false;
    mdma_usb_level=0;
    capture_source=CAP_SILENT;
#if MDMA_NETWORK
    mdma_factory_network_stop();
    mdma_network_disconnect();
    if(net.active || plat_wifi_state()!=NET_OFF)plat_wifi_on(0);
    net.active=false;net.save=0;
    mdma_bt_enable(0);mdma_source_enable(0);mdma_ble_enable(0);
#endif
    panel_feedback("STOPPING AUDIO AND RADIOS");
}

static void panel_factory_reset_poll(void)
{
    const uint32_t elapsed=fm1_ms-factory_reset_at;
#if MDMA_NETWORK
    mdma_network_service(0);
    if(plat_wifi_state()!=NET_OFF || mdma_bt_busy() || mdma_source_busy() || mdma_ble_enabled()){
        if(elapsed<3000u)return;
        factory_reset_pending=false;
        panel_feedback("RADIO DID NOT STOP. RETRY");
        return;
    }
#endif
    if(elapsed<100u || (!quiet() && elapsed<1500u))return;
    factory_reset_pending=false;
    if(!quiet()){panel_feedback("AUDIO DID NOT STOP. RETRY");return;}
    uint32_t owned=0;
    for(unsigned i=0;i<10;i++){
        uint32_t seq;
        /* MGR7 unpack uses project_work as its destination: the wire
         * payload must not alias that buffer. */
        unsigned state=groove_slot(i,storage_wire,&seq,0);
        if(state==FLASH_READ_ERROR || (i<2 && state==FLASH_UNKNOWN)){
            panel_feedback("DATA AREA BLOCKED");
            return;
        }
        /* Some boards reserve a return-point sector for other data.
         * An unowned optional slot stays untouched, just as on normal SAVE. */
        if(state==FLASH_OWNED)owned|=1u<<i;
    }
#if MDMA_NETWORK
    if(mdma_factory_wifi(0)){
        panel_feedback("WI-FI AREA BLOCKED");
        return;
    }
#endif
    /* Prevent background writes if the operation fails partway through. */
    groove_save_ready=false;
    for(unsigned i=0;i<10;i++)if(owned>>i&1u){
        uint32_t seq,ticks;
        fm1_wdt_feed();
        if(fl_erase4k(point_physical(GROOVE_BASE+i*GROOVE_SECTOR),&ticks) ||
           groove_slot(i,storage_wire,&seq,0)!=FLASH_BLANK){
            panel_feedback("ERASE FAILED. RETRY");
            return;
        }
    }
#if MDMA_NETWORK
    if(mdma_factory_wifi(1)){
        panel_feedback("ERASE FAILED. RETRY");
        return;
    }
#endif
    creative_action(CREATIVE_CLEAR);
    fm1_reboot();
}
#else
static void panel_factory_user_reset(void){panel_feedback("RESET REQUIRES HARDWARE");}
#endif
