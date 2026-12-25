/* SPDX-License-Identifier: GPL-3.0-only */
#include "mdma_creative.h"
#ifdef MDMA_PANEL_LCD
static void session_change(unsigned city);
#endif
#define MDMA_STORAGE_UNITY
#include "storage.c"

#define GROOVE_BASE 0xB1000u
#define GROOVE_SECTOR 4096u
#define GROOVE_END (GROOVE_BASE + 2u * GROOVE_SECTOR)
#define GROOVE_LEGACY 22u
#define GROOVE_V2 (GROOVE_LEGACY + 2u * 92u)
#define GROOVE_V3_CITY (115u + 5u * 32u * 2u + LAYER_COUNT * FX_CONTROLS)
#define GROOVE_V3 (8u + FACTORY_COUNT * GROOVE_V3_CITY)
#define GROOVE_V4_CITY (GROOVE_V3_CITY + 16u)
#define GROOVE_V4 (8u + FACTORY_COUNT * GROOVE_V4_CITY)
#define GROOVE_V5_CITY (GROOVE_V4_CITY + 1u)
#define GROOVE_V5 (8u + CITY_COUNT * GROOVE_V5_CITY)
#define GROOVE_CITY_BYTES (GROOVE_V5_CITY + 5u*4u)
#define SHAPE_START (8u + CITY_COUNT * GROOVE_CITY_BYTES)
#define GROOVE_RECORD (SHAPE_START + (SHAPE_CAP*sizeof(StepShape)))
_Static_assert(GROOVE_RECORD <= GROOVE_SECTOR - MDMA_STORE_HEADER - 4u, "city records exceed SAVE slot");
_Static_assert(FL_GUARD(GROOVE_BASE, 2u * GROOVE_SECTOR), "groove pair outside app store");
static MdmaStore groove_store;
static bool groove_save_ready,background_save,safe_boot;
#define POINT_BASE 0xF4000u
_Static_assert(FL_GUARD(POINT_BASE,8u*GROOVE_SECTOR),"return points outside store");
static unsigned save_row,save_action,save_kind;
static bool save_current_city; /* main save row: false writes every city, true only the current one */
static bool point_available[5],point_present[5];
static const char *point_block_reason[5];
static unsigned point_physical(uint32_t a)
{
    return a<GROOVE_END?a:POINT_BASE+(a-GROOVE_END);
}
static uint8_t tempo_manual[CITY_COUNT];

static bool groove_read_error;
static bool groove_read(void *ctx, uint32_t a, void *p, uint32_t n)
{
    (void)ctx;
    if (FL_IN(a,n,GROOVE_BASE,GROOVE_BASE+10u*GROOVE_SECTOR) && st_read(point_physical(a),p,n)==0)
        return true;
    groove_read_error=true;
    return false;
}
static bool groove_write(void *ctx, uint32_t a, const void *p, uint32_t n)
{
    (void)ctx;
    return FL_IN(a,n,GROOVE_BASE,GROOVE_BASE+10u*GROOVE_SECTOR) && fl_write(point_physical(a),p,n)==0;
}
/* Keep the 4072-byte record within one flash sector. Row flag 2 stores
 * gains in spare high bits of variation/origin and the 7-bit mixer controls.
 * Flat rows keep the original layout byte-for-byte. */
static void pack_city_eq(uint8_t *row,unsigned city)
{
    for(unsigned l=0;l<LAYER_COUNT;++l){
        const uint8_t *v=panel_eq[city][l];
        if(v[0]!=EQ_FLAT || v[1]!=EQ_FLAT || v[2]!=EQ_FLAT || v[3]!=EQ_FLAT)row[34]=2;
    }
    if(row[34]!=2)return;
    for(unsigned l=0;l<LAYER_COUNT;++l){
        const uint8_t *v=panel_eq[city][l];
        row[99+l]|=v[0]<<4;
        row[105+l]|=v[1]<<4;
        for(unsigned b=0;b<4;++b){
            row[7+4*l+b]|=((v[2]>>b)&1)<<7;
            row[GROOVE_V3_CITY-24+4*l+b]|=((v[3]>>b)&1)<<7;
        }
    }
}
static void unpack_city_eq(uint8_t *row,uint8_t eq[LAYER_COUNT][4])
{
    for(unsigned l=0;l<LAYER_COUNT;++l){
        uint8_t *v=eq[l];
        v[0]=row[99+l]>>4;row[99+l]&=15;
        v[1]=row[105+l]>>4;row[105+l]&=15;
        v[2]=v[3]=0;
        for(unsigned b=0;b<4;++b){
            uint8_t *mix=row+7+4*l+b,*fx=row+GROOVE_V3_CITY-24+4*l+b;
            v[2]|=(*mix>>7)<<b;*mix&=127;
            v[3]|=(*fx>>7)<<b;*fx&=127;
        }
    }
    row[34]=0;
}
static void groove_encode(uint8_t *p)
{
    memset(p, 0, GROOVE_RECORD);
    put32(p, 0x3652474Du); /* MGR6 */
    p[4] = active_city;
    p[5] = city_count;
    memcpy(p+SHAPE_START,step_shapes,(SHAPE_CAP*sizeof(StepShape)));
    for (unsigned city = 0; city < city_count; ++city) {
        const GrooveEdit *e = &groove_edits[city];
        uint8_t *record = p + 8u + city * GROOVE_CITY_BYTES;
        unsigned pos=GROOVE_V5_CITY;
        for(unsigned l=0;l<LAYER_COUNT;++l) if(l!=3){put32(record+pos,city_voice_edit[city][l]);pos+=4;}
        record[0] = e->bpm; record[1] = e->scene; record[2] = layer_variation[city][0];
        record[3] = e->drum; record[4] = e->bass; record[5] = e->tone; record[6] = e->lead;
        memcpy(record + 7, panel_mix[city], 24);
        memset(record + 31, 0, 4);
        record[31] = city_lead_alien[city];
        record[32] = city_bass_alien[city];
        record[33] = city_ghost_grid[city];
        record[GROOVE_V4_CITY] = city_recipe[city];
        memcpy(record + GROOVE_V3_CITY - LAYER_COUNT * FX_CONTROLS,
               panel_fx[city], sizeof panel_fx[city]);
        for (unsigned slot = 0; slot < 32; ++slot) {
            const uint16_t mask = panel_kick[city][slot];
            record[35 + 2 * slot] = (uint8_t)mask;
            record[36 + 2 * slot] = (uint8_t)(mask >> 8);
        }
        memcpy(record + 99, layer_variation[city], LAYER_COUNT);
        memcpy(record + 105, layer_origin[city], LAYER_COUNT);
        record[111] = city_tonic[city];
        record[112] = city_major[city];
        record[113] = city_swing[city];
        record[114] = tempo_manual[city];
        put32(record + GROOVE_V3_CITY, city_lead_home[city]);
        put32(record + GROOVE_V3_CITY + 4u, city_lead_borrowed[city]);
        put32(record + GROOVE_V3_CITY + 8u, city_ghost_time_q12[city]);
        put32(record + GROOVE_V3_CITY + 12u, (uint32_t)city_ghost_offset[city]);
        pack_city_eq(record,city);
        for (unsigned lane = 0; lane < 5; ++lane) {
            for (unsigned slot = 0; slot < 32; ++slot) {
                const unsigned offset = 115u + 2u * (lane * 32u + slot);
                const uint16_t mask = panel_drum[city][lane][slot];
                record[offset] = (uint8_t)mask;
                record[offset + 1] = (uint8_t)(mask >> 8);
            }
        }
    }
}

static bool valid_lead_edits(uint32_t value)
{
    if (value >> 28) return false;
    for (unsigned parameter = 0; parameter < LEAD_EDIT_COUNT; ++parameter) {
        const int32_t detent = lead_edit_detent(value, parameter);
        if (detent < -20 || detent > 20) return false;
    }
    return true;
}

static bool valid_shapes(const uint8_t *p,unsigned cities,unsigned capacity)
{
    for(unsigned i=0;i<capacity;++i){
        const uint8_t *e=p+SHAPE_START+i*6u;
        const unsigned key=e[0]+256u*e[1];
        if(key&MELODY_GROUP){
            unsigned offset=((key&0x7fffu)-1u)%3072u;
            if(record_city(key)>=cities || offset>=EDIT_END)return false;
            if(offset>=LOCK_BASE){
                for(unsigned j=0;j<4;++j)if((int8_t)e[2+j]<-10 || (int8_t)e[2+j]>10)return false;
            }else if(offset>=RULE_BASE){
                if((int8_t)e[2]<-100 || (int8_t)e[2]>0 || e[3]>3 || e[4]>3 ||
                   (int8_t)e[5]<-10 || (int8_t)e[5]>10)return false;
            }else for(unsigned j=0;j<4;++j){
                int v=(int8_t)e[2+j];
                if(v<STEP_TIE || v>96 || (v>0 && v<24))return false;
            }
        }else{
            if(key>cities*3072u)return false;
            for(unsigned j=0;j<4;++j)if((int8_t)e[2+j]<-10||(int8_t)e[2+j]>10)return false;
        }
        for(unsigned j=0;key && j<i;++j){
            const uint8_t *other=p+SHAPE_START+j*6;
            if(other[0]==e[0] && other[1]==e[1])return false;
        }
    }
    return true;
}
static bool groove_decode(const uint8_t *p, uint32_t n, bool apply)
{
    if (n != GROOVE_LEGACY && n != GROOVE_V2 && n != GROOVE_V3 && n != GROOVE_V4 && n != GROOVE_V5 && n != GROOVE_RECORD) return false;
    const unsigned version = n == GROOVE_RECORD ? 6u : n == GROOVE_V5 ? 5u : n == GROOVE_V4 ? 4u : n == GROOVE_V3 ? 3u : n == GROOVE_V2 ? 2u : 1u;
    const unsigned cities = version >= 5u ? p[5] : version >= 3u ? FACTORY_COUNT : 2u;
    const unsigned city_bytes = version == 6u ? GROOVE_CITY_BYTES : version == 5u ? GROOVE_V5_CITY : version == 4u ? GROOVE_V4_CITY
                                               : version == 3u ? GROOVE_V3_CITY : 7u;
    if (get32(p) != (0x3052474Du | version << 24) || p[4] >= cities || p[6] || p[7]) return false;
    if (version >= 5u ? (cities < FACTORY_COUNT || cities > CITY_COUNT) : p[5] > (version == 1u)) return false;
    uint32_t used_recipes = 0;
    uint8_t plain[GROOVE_CITY_BYTES], gains[LAYER_COUNT][4];

    for (unsigned city = 0; city < cities; ++city) {
        const uint8_t *e = p + 8u + city * city_bytes;
        if(version==6 && e[34]==2){
            memcpy(plain,e,sizeof plain);
            unpack_city_eq(plain,gains);
            e=plain;
        }
        if (e[0] < 60 || e[0] > 240 || e[1] > 3 || e[2] > 7 ||
            e[3] > 100 || e[4] > 100 || e[5] > 100 || e[6] > LEAD_CUTOFF_LAST) return false;
        if (version != 1u) {
            const uint8_t *ext = version >= 3u ? e + 7 : p + GROOVE_LEGACY + city * 92u;
            for (unsigned k = 0; k < 28; ++k)
                if (ext[k] > 127) return false;
        }
        if (version >= 3u) {
            if (e[111] > 11 || e[112] > 1 || e[113] > 40 || e[114] > 1 || e[31] > 1) return false;
            for (unsigned i = GROOVE_V3_CITY - LAYER_COUNT * FX_CONTROLS; i < GROOVE_V3_CITY; ++i)
                if (e[i] > 127) return false;
        }
        if (version >= 5u) {
            const unsigned recipe = e[GROOVE_V4_CITY];
            if (e[32] > 1 || recipe > RECIPE_COUNT ||
                ((city < FACTORY_COUNT) != (recipe == 0)) ||
                (recipe && (used_recipes & (1u << recipe)))) return false;
            if (recipe) used_recipes |= 1u << recipe;
        }
        if(version==6u && e[33]>1)return false;
        if(version==6u) for(unsigned k=0;k<5;++k)
            if(!valid_lead_edits(get32(e+GROOVE_V5_CITY+4u*k))) return false;
        if (version >= 4u) {
            const int32_t offset = (int32_t)get32(e + GROOVE_V3_CITY + 12u);
            if (offset < -32768 || offset > 32768 ||
                !valid_lead_edits(get32(e + GROOVE_V3_CITY)) ||
                !valid_lead_edits(get32(e + GROOVE_V3_CITY + 4u))) return false;
        }
        if (version >= 3u)
            for (unsigned layer = 0; layer < LAYER_COUNT; ++layer)
                if (e[99 + layer] > (version==6 && e[34]==1 ? 63 : 7) || e[105 + layer] >= cities) return false;
    }
    if(version==6u && !valid_shapes(p,cities,SHAPE_CAP))return false;
    if (!apply) return true;
    ++edit_generation;clear_live_steps();
    if(version==6u)memcpy(step_shapes,p+SHAPE_START,(SHAPE_CAP*sizeof(StepShape)));
    else memset(step_shapes,0,(SHAPE_CAP*sizeof(StepShape)));
    draft.ready=draft.preview=false;

#ifdef MDMA_PANEL_LCD
    session_change(p[4]);
#endif
    active_city = p[4];
    city_count = cities < FACTORY_COUNT ? FACTORY_COUNT : (uint8_t)cities;
    for (unsigned city = 0; city < cities; ++city) {
        const uint8_t *e = p + 8u + city * city_bytes;
        if(version==6 && e[34]==2){
            memcpy(plain,e,sizeof plain);
            unpack_city_eq(plain,panel_eq[city]);
            e=plain;
        } else memset(panel_eq[city],EQ_FLAT,sizeof panel_eq[city]);
        groove_edits[city] = (GrooveEdit){e[0], e[1], e[2], e[3], e[4], e[5], e[6]};
        for (unsigned layer = 0; layer < LAYER_COUNT; ++layer) {
            layer_variation[city][layer] = version >= 3u ? (e[99 + layer]&7u) : e[2];
            layer_origin[city][layer] = version >= 3u ? e[105 + layer] : (uint8_t)city;
        }
        unsigned pos=GROOVE_V5_CITY;
        for(unsigned l=0;l<LAYER_COUNT;++l) if(l!=3){
            city_voice_edit[city][l]=version==6u?get32(e+pos):0;pos+=4;
        }
        city_tonic[city] = version >= 3u ? e[111] : 0;
        city_major[city] = version >= 3u ? e[112] : 0;
        city_swing[city] = version >= 3u ? e[113] : 10;
        tempo_manual[city] = version >= 3u ? e[114] : 0;
        city_lead_alien[city] = version >= 3u ? e[31] : 0;
        city_ghost_grid[city]=version==6u?e[33]:0;
        city_bass_alien[city] = version >= 5u ? e[32] : 0;
        city_recipe[city] = version >= 5u ? e[GROOVE_V4_CITY] : 0;
        const uint32_t legacy_cutoff = (uint32_t)((int32_t)e[6] - LEAD_CUTOFF_DEFAULT) & 63u;
        city_lead_home[city] = version >= 4u ? get32(e + GROOVE_V3_CITY) : legacy_cutoff;
        city_lead_borrowed[city] = version >= 4u ? get32(e + GROOVE_V3_CITY + 4u) : legacy_cutoff;
        city_ghost_time_q12[city] = version >= 4u ? get32(e + GROOVE_V3_CITY + 8u) : 0;
        city_ghost_offset[city] = version >= 4u ? (int32_t)get32(e + GROOVE_V3_CITY + 12u) : 0;
        for (unsigned lane = 0; lane < 5; ++lane) {
            for (unsigned slot = 0; slot < 32; ++slot) {
                const unsigned offset = 115u + 2u * (lane * 32u + slot);
                panel_drum[city][lane][slot] = version >= 3u
                    ? (uint16_t)(e[offset] | (uint16_t)e[offset + 1] << 8) : 0;
            }
        }
        if (version == 1u) {
            memset(panel_fx[city], 0, sizeof panel_fx[city]);
            for (unsigned layer = 0; layer < LAYER_COUNT; ++layer)
                panel_fx[city][layer][FX_DLY] = p[5] ? 127 : 0;
        } else {
            const uint8_t *ext = version >= 3u ? e + 7 : p + GROOVE_LEGACY + city * 92u;
            memcpy(panel_mix[city], ext, 24);
            if (version >= 3u) {
                memcpy(panel_fx[city], e + GROOVE_V3_CITY - LAYER_COUNT * FX_CONTROLS,
                       sizeof panel_fx[city]);
            } else {
                for (unsigned layer = 0; layer < LAYER_COUNT; ++layer)
                    memcpy(panel_fx[city][layer], ext + 24, FX_CONTROLS);
            }
            for (unsigned slot = 0; slot < 32; ++slot)
                panel_kick[city][slot] = (uint16_t)(ext[28 + 2 * slot] | (uint16_t)ext[29 + 2 * slot] << 8);
        }
    }
    groove_tone = groove_edits[active_city].tone;
    lead_cutoff_turn((int32_t)groove_edits[active_city].lead - lead_cutoff_position);
    groove_publish();
    panel_publish();
    ++lead_recall_serial;
    return true;
}
#include "mdma_project.c"

enum { FLASH_UNKNOWN, FLASH_BLANK, FLASH_OWNED, FLASH_READ_ERROR };
static unsigned groove_slot(unsigned slot, uint8_t *payload, uint32_t *sequence, uint32_t *length)
{
    const uint32_t a=GROOVE_BASE+slot*GROOVE_SECTOR;
    uint32_t n=0;
    groove_read_error=false;
    *sequence=check_slot(&groove_store,(uint8_t)(slot/2),(uint8_t)(slot&1),&n);
    if(*sequence && (n==GROOVE_RECORD || n==GROOVE_V5 || n==GROOVE_V4 || n==GROOVE_V3 || n==GROOVE_V2 || n==GROOVE_LEGACY) && groove_read(0,a+MDMA_STORE_HEADER,payload,n) &&
       project_load(payload,n,false)) {if(length) *length=n;return FLASH_OWNED;}
    if(slot>=2 && *sequence && n==1 && groove_read(0,a+MDMA_STORE_HEADER,payload,1) && !payload[0]) {if(length)*length=1;return FLASH_OWNED;}
    *sequence=0;
    if(groove_read_error)return FLASH_READ_ERROR;
    uint8_t part[128];
    for(unsigned i=0;i<GROOVE_SECTOR;i+=sizeof part) {
        if(!groove_read(0,a+i,part,sizeof part)) return FLASH_READ_ERROR;
        for(unsigned j=0;j<sizeof part;j++) if(part[j]!=255) return FLASH_UNKNOWN;
    }
    return FLASH_BLANK;
}
static bool slot_writable(unsigned state)
{
    return state == FLASH_BLANK || state == FLASH_OWNED;
}
static bool groove_erase(void *ctx,uint32_t addr)
{
    (void)ctx;
    if(!FL_IN(addr,GROOVE_SECTOR,GROOVE_BASE,GROOVE_BASE+10u*GROOVE_SECTOR) || (addr&4095u))return false;
    uint8_t p[GROOVE_RECORD];
    uint32_t seq,ticks;
    return slot_writable(groove_slot((addr-GROOVE_BASE)/GROOVE_SECTOR,p,&seq,0)) &&
           seq==groove_store.target_seq && fl_erase4k(point_physical(addr),&ticks)==0;
}
#ifdef MDMA_PANEL_LCD
static void panel_set_notice(const char *text);
static void panel_save_complete(void);
static void groove_show(const char *text)
{
    panel_set_notice(text);
}
#else
static void groove_show(const char *text)
{
    draw_text_box(0,196,240,&FONT_S,text,C_OFF,1);
}
#endif
static void groove_show_settings(void)
{
#ifndef MDMA_PANEL_LCD
    const GrooveEdit *e=&groove_edits[active_city];
    char line[]="BUZIOS S1 V1 BPM 132";
    const CityRecipe *recipe = city_get_recipe(active_city);
    const char *city = recipe ? recipe->name : city_label[active_city];
    unsigned length = 0;
    while (city[length] && length < 6u) { line[length] = city[length]; ++length; }
    while (length < 6) line[length++] = ' ';
    line[8]=(char)('1'+e->scene);
    line[11]=(char)('1'+layer_variation[active_city][0]);
    line[17]=(char)('0'+e->bpm/100);
    line[18]=(char)('0'+e->bpm/10%10);
    line[19]=(char)('0'+e->bpm%10);
    groove_show(line);
#endif
}
/* Identify the backed-up city by recipe, independent of the live slot order. */
enum { RETURN_POINT_KIND=2, UNKNOWN_BANK=FACTORY_COUNT+RECIPE_COUNT };
static unsigned backup_bank=UNKNOWN_BANK;
static unsigned backup_identity(const uint8_t *data,unsigned length)
{
    if(length!=GROOVE_RECORD)return UNKNOWN_BANK;
    if(get32(data)==PROJECT_MAGIC){
        if(!project_unpack(project_work,data))return UNKNOWN_BANK;
        data=project_work;
    }
    unsigned city=data[4];
    if(city<FACTORY_COUNT)return city;
    if(city>=CITY_COUNT)return UNKNOWN_BANK;
    unsigned recipe=data[8+city*GROOVE_CITY_BYTES+GROOVE_V4_CITY];
    return recipe && recipe<=RECIPE_COUNT?FACTORY_COUNT+recipe-1:UNKNOWN_BANK;
}

/* The codec must still round-trip a legacy image unchanged. Only opening
 * the main set (boot or verified USB restore) stages an upgrade in RAM. */
static enum { AUTO_ON, AUTO_CITY_ONLY, AUTO_NEW_PROJECT } autosave_suspended;
static bool legacy_main;
static bool open_main_set(const uint8_t *wire,unsigned n)
{
    if(!project_load(wire,n,true))return false;
    /* In recovery, export the last readable set in its original format.
     * A damaged sibling sector must never force a conversion. */
    if(!groove_save_ready)return true;
    legacy_main=!project_mode;
    autosave_suspended=legacy_main?AUTO_NEW_PROJECT:AUTO_ON;
    project_mode=live_expand=true;
    save_current_city=false;
    return true;
}

static void save_probe_boot(void)
{
    legacy_main=false;
    autosave_suspended=AUTO_ON;
    save_current_city=false;
    groove_save_ready=false;
    backup_bank=UNKNOWN_BANK;
    if(safe_boot || !flash_ok){
        for(unsigned i=0;i<5;i++){
            point_available[i]=point_present[i]=false;
            point_block_reason[i]=safe_boot?"SAFE MODE":"SAVE UNAVAILABLE";
        }
        groove_show(point_block_reason[0]);
        return;
    }
    const MdmaFlash f={groove_read,groove_write,groove_erase,0,GROOVE_BASE,GROOVE_SECTOR};
    if(!mdma_store_init(&groove_store,&f)) {
        groove_show("SAVE UNAVAILABLE");return;
    }
    uint8_t a[GROOVE_RECORD],b[GROOVE_RECORD];
    uint32_t sa,sb,na=0,nb=0;
    const unsigned va=groove_slot(0,a,&sa,&na),vb=groove_slot(1,b,&sb,&nb);
    groove_save_ready=slot_writable(va) && slot_writable(vb);
    for(unsigned k=1;k<=4;++k){
        uint32_t x,y,nx=0,ny=0;
        unsigned first=groove_slot(k*2,a,&x,&nx), second=groove_slot(k*2+1,b,&y,&ny);
        point_available[k]=slot_writable(first) && slot_writable(second);
        point_block_reason[k]=first==FLASH_READ_ERROR || second==FLASH_READ_ERROR ? "READ ERROR" : "AREA IN USE";
        point_present[k]=(x>y?nx:ny)>1;
        if(k==RETURN_POINT_KIND)backup_bank=backup_identity(x>y?a:b,x>y?nx:ny);
    }
    if(sa && groove_slot(0,a,&sa,&na)!=FLASH_OWNED)groove_save_ready=false;
    if(sb && groove_slot(1,b,&sb,&nb)!=FLASH_OWNED)groove_save_ready=false;
    if(sa||sb) {
        if(!open_main_set(sa>=sb?a:b,sa>=sb?na:nb)){
            groove_save_ready=false;
            groove_show("SAVE PROTECTED");
            return;
        }
        groove_show_settings();
    } else {
        if(groove_save_ready)project_mode=live_expand=true;
        groove_show(groove_save_ready?"NO GROOVE SAVE":"SAVE AREA USED");
    }
}
static void city_select(unsigned city, bool preserve_performance)
{
    /* Background autosave owns a copy of the earlier project. Live city
     * selection must stay responsive; explicit saves still block input. */
    if(mdma_store_pending(&groove_store) && !background_save) return;
    groove_edits[active_city].lead=(uint8_t)lead_cutoff_position;
    const unsigned old = active_city;
    if (preserve_performance) {
        /* Tempo belongs to the destination even during a live handoff. */
        select_scene(city,groove_edits[old].scene);
        city_tonic[city] = city_tonic[old];
        city_major[city] = city_major[old];
        for(unsigned l=0;l<LAYER_COUNT;++l)
            if(l!=1 && l!=3)layer_variation[city][l]=layer_variation[old][l];
    }
#ifdef MDMA_PANEL_LCD
    session_change(city);
#endif
    active_city = (uint8_t)city;
    const GrooveEdit *e=&groove_edits[active_city];
    lead_cutoff_turn((int32_t)e->lead-lead_cutoff_position);
    groove_tone=e->tone;
    groove_publish();
    panel_publish();
    groove_show_settings();
}
/* Merges operate on expanded rows. Only the active city's sparse
 * records change. Global Studio settings belong to SAVE ALL. */
static uint8_t stored_rows[PROJECT_BYTES] __attribute__((section(".pool")));
/* Autosave and row loading are synchronous foreground jobs. The store
 * copies a requested write into its own pending buffer before returning. */
static uint8_t storage_wire[GROOVE_RECORD];
static bool load_rows(unsigned kind,bool *extended)
{
    uint32_t n;
    uint8_t *wire=storage_wire;
    if(kind){
        /* Match the boot scan. A newer CRC-valid but invalid project must
         * not hide a readable backup. A committed deletion still wins.
         * Reuse the wire buffer so recovery needs no extra sector of RAM. */
        if(kind>=MDMA_STORE_KINDS || safe_boot || !flash_ok || mdma_store_pending(&groove_store))return false;
        uint32_t a,b;
        const unsigned first=groove_slot(2*kind,wire,&a,0);
        const unsigned second=groove_slot(2*kind+1,wire,&b,&n);
        if(!slot_writable(first) || !slot_writable(second))point_available[kind]=false;
        if(first==FLASH_READ_ERROR || second==FLASH_READ_ERROR || a==b)return false;
        if(a>b){
            uint32_t check;
            if(groove_slot(2*kind,wire,&check,&n)!=FLASH_OWNED || check!=a)return false;
        }
    }else if(!mdma_store_load(&groove_store,kind,wire,GROOVE_RECORD,&n))return false;
    if(n!=GROOVE_RECORD)return false;
    *extended=get32(wire)==PROJECT_MAGIC;
    if(*extended)return project_unpack(stored_rows,wire) && project_apply(stored_rows,false);
    if(!groove_decode(wire,n,false))return false;
    memset(stored_rows,0,sizeof stored_rows);
    memcpy(stored_rows,wire,n);
    return true;
}
static bool point_restore(unsigned kind)
{
    uint8_t *saved=stored_rows,*current=project_work;
    bool extended;
    if(!load_rows(kind,&extended))return false;
    capture_project(current);
    const unsigned capacity=edit_capacity();
    unsigned from=saved[4], to=from;
    uint8_t *row=saved+8u+from*GROOVE_CITY_BYTES;
    if(from>=FACTORY_COUNT){
        for(to=FACTORY_COUNT;to<city_count && city_recipe[to]!=row[GROOVE_V4_CITY];++to){}
        /* A city backup contains its recipe. Reuse a free slot without
         * replacing a different custom city or changing live state on failure. */
        if(to==city_count){
            if(to>=CITY_COUNT)return false;
            current[5]=(uint8_t)(to+1);
        }
    }
    for(unsigned l=0;l<LAYER_COUNT;++l){
        unsigned origin=row[105+l]&15;
        if(origin>=FACTORY_COUNT){
            unsigned id=saved[8+origin*GROOVE_CITY_BYTES+GROOVE_V4_CITY];
            for(origin=FACTORY_COUNT;origin<city_count && city_recipe[origin]!=id;++origin){}
            if(origin==city_count)origin=to;
        }
        row[105+l]=(row[105+l]&0xf0)|(uint8_t)origin;
    }
    StepShape merged[LIVE_CAP];
    memset(merged,0,sizeof merged);
    unsigned count=0;
    for(unsigned i=0;i<LIVE_CAP;++i)
        if(step_shapes[i].key && record_city(step_shapes[i].key)!=to)merged[count++]=step_shapes[i];
    for(unsigned i=0;i<LIVE_CAP;++i){
        StepShape copy;
        memcpy(&copy,saved+SHAPE_START+i*6,6);
        if(!copy.key || record_city(copy.key)!=from)continue;
        if(count>=capacity)return false;
        copy.key=(uint16_t)((copy.key&MELODY_GROUP)|(1u+to*3072u+((copy.key&0x7fffu)-1u)%3072u));merged[count++]=copy;
    }
    memcpy(current+SHAPE_START,merged,sizeof merged);
    memcpy(current+8+to*GROOVE_CITY_BYTES,row,GROOVE_CITY_BYTES);
    current[4]=(uint8_t)to;
    if(!valid_shapes(current,current[5],LIVE_CAP) || !groove_decode(current,GROOVE_RECORD,true))return false;
    queued_city=CITY_COUNT;
    memcpy(step_shapes,current+SHAPE_START,sizeof step_shapes);
    return true;
}
/* Saves only the current city into the main slot: the stored record is loaded, the current city's
 * row and step shapes are replaced and everything else is kept as it was saved. It needs a main save
 * with the same city layout. */
static bool save_merge_city(uint8_t *out)
{
    bool extended;
    if(!load_rows(0,&extended) || extended!=project_mode)return false;
    const unsigned capacity=extended?LIVE_CAP:SHAPE_CAP;
    uint8_t *dest=stored_rows,*live=project_work;
    const unsigned city=active_city;
    if(dest[5]!=city_count||city>=city_count)return false;
    for(unsigned c=FACTORY_COUNT;c<city_count;++c)
        if(dest[8u+c*GROOVE_CITY_BYTES+GROOVE_V4_CITY]!=city_recipe[c])return false;
    capture_project(live);
    StepShape merged[LIVE_CAP];
    memset(merged,0,sizeof merged);
    unsigned count=0;
    for(unsigned i=0;i<capacity;++i){
        StepShape copy;
        memcpy(&copy,dest+SHAPE_START+i*6,6);
        if(copy.key && record_city(copy.key)!=city)merged[count++]=copy;
    }
    for(unsigned i=0;i<capacity;++i){
        StepShape copy;
        memcpy(&copy,live+SHAPE_START+i*6,6);
        if(!copy.key || record_city(copy.key)!=city)continue;
        if(count>=capacity)return false;
        merged[count++]=copy;
    }
    memcpy(dest+SHAPE_START,merged,sizeof merged);
    memcpy(dest+8u+city*GROOVE_CITY_BYTES,live+8u+city*GROOVE_CITY_BYTES,GROOVE_CITY_BYTES);
    dest[4]=(uint8_t)city;
    if(extended)return project_apply(dest,false) && project_pack(out,dest);
    memcpy(out,dest,GROOVE_RECORD);
    return groove_decode(out,GROOVE_RECORD,false);
}
enum { SAVE_MAIN, SAVE_POINT, SAVE_ROWS };
#if defined(MDMA_PANEL_LCD) || defined(TEST_AUTOSAVE)
static uint32_t autosave_hash;
static uint32_t saved_fingerprint(uint8_t *work)
{
    unsigned size=GROOVE_RECORD;
    if(get32(work)==PROJECT_MAGIC){
        if(!project_unpack(project_work,work))return 0;
        work=project_work;
        size=PROJECT_BYTES;
    }
    for(unsigned i=0;i<work[5];++i)put32(work+8+i*GROOVE_CITY_BYTES+GROOVE_V3_CITY+8,0);
    return mdma_crc32(work,size);
}
#endif
static bool pending_single, restore_pending, restore_failed;
/* Check the same invariants as boot before staging any flash operation.
 * Only a restore point can be deleted with a one-byte tombstone. */
static bool request_city_write(uint8_t kind, const uint8_t *record, uint32_t size)
{
    if (safe_boot) return false;
    const bool deletion = kind && size == 1 && record[0] == 0;
    if (!deletion && (size != GROOVE_RECORD || !project_load(record, size, false)))
        return false;
    return mdma_store_request(&groove_store, kind, record, size);
}

/* Preserve both copies after any uncertain write. Boot rescans each
 * pair independently before allowing another erase. */
static void protect_failed_save(unsigned kind)
{
    if(!kind)groove_save_ready=false;
    else {
        point_available[kind]=false;
        point_block_reason[kind]="WRITE ERROR";
    }
}

static bool save_radio_streaming(void)
{
#if MDMA_NETWORK
    extern int mdma_network_audio(void);
    return mdma_network_audio()>=2;
#else
    return false;
#endif
}

static void save_probe_poll(bool pressed)
{
    if(safe_boot){if(pressed)groove_show("SAFE MODE");return;}
    if(!mdma_store_pending(&groove_store))background_save=false;
    if(pressed && save_kind && save_action==1){
        groove_show(point_restore(save_kind)?"BACKUP LOADED":"BACKUP UNAVAILABLE");return;
    }
    if(pressed && (save_kind?!point_available[save_kind]:!groove_save_ready)) {groove_show("SAVE BLOCKED");return;}
    if(pressed && !mdma_store_pending(&groove_store)){
        uint8_t p[GROOVE_RECORD];
        groove_edits[active_city].lead=(uint8_t)lead_cutoff_position;
        if(!save_kind && save_current_city){
            if(legacy_main){groove_show("SAVE ALL CITIES FIRST");return;}
            if(!save_merge_city(p)){groove_show("SAVE ALL CITIES FIRST");return;}
        }else if(!(save_kind && save_action==2) && !project_encode(p)){
            groove_show("PROJECT TOO LARGE");return;
        }
        if(save_kind && save_action==2)p[0]=0;
        if(!request_city_write(save_kind,p,save_kind&&save_action==2?1:sizeof p)) {groove_show("SAVE FAIL");return;}
        pending_single=!save_kind && save_current_city;
        groove_enabled=0;
        groove_show("STOPPING FOR SAVE");
        return;
    }
    if(!groove_save_ready && !mdma_store_pending(&groove_store)) return;
    const MdmaStoreStep status=mdma_store_service(&groove_store,quiet()&&!fm1_in.notes&&!save_radio_streaming());
    if(status==MDMA_STORE_DONE){
        uint8_t record[GROOVE_RECORD];
        uint32_t n;
        const unsigned kind=groove_store.kind;
        bool ok=load_record(&groove_store,kind,record,sizeof record,&n,true) &&
            n==groove_store.stage_len && ((kind && n==1 && record[0]==0)||project_load(record,n,false));
        for(unsigned i=0;ok&&i<n;i++) if(record[i]!=groove_store.stage[i]) ok=false;
        if(!kind){
            /* A single city does not include project-wide Studio settings.
             * Keep the format guard until a full main record is verified. */
            if(ok && !background_save && !restore_pending){
                if(!pending_single){
                    autosave_suspended=AUTO_ON;
                    legacy_main=false;
                }
                else if(autosave_suspended!=AUTO_NEW_PROJECT)autosave_suspended=AUTO_CITY_ONLY;
            }
            pending_single=false;
            if(restore_pending){
                restore_pending=false;
                if(ok)ok=open_main_set(record,n);
                restore_failed=!ok;
                if(ok)queued_city=CITY_COUNT;
            }
        }
        if(!ok)protect_failed_save(kind);
        if(ok && kind)point_present[kind]=n>1;
        if(ok && kind==RETURN_POINT_KIND){
            backup_bank=backup_identity(record,n);
            if(n==1)save_action=0;
        }
#if defined(MDMA_PANEL_LCD) || defined(TEST_AUTOSAVE)
        if(ok && !kind)autosave_hash=saved_fingerprint(record);
#endif
        /* The user can change mode while an older autosave is in flight.
         * Never dismiss a review or report a manual save for that write. */
        if(background_save){
            background_save=false;
            if(ok)return;
        }
        const char *saved=kind?(n==1?"BACKUP DELETED":"BACKUP SAVED"):
            legacy_main?"SAVE ALL TO CONVERT":
            autosave_suspended?"CITY SAVED":"SAVED AND VERIFIED";
        groove_show(ok?saved:"SAVE VERIFY FAIL");
#ifdef MDMA_PANEL_LCD
        if(ok)panel_save_complete();
#endif
    } else if(status==MDMA_STORE_FAILED) {
        pending_single=false;
        if(restore_pending){restore_failed=true;restore_pending=false;}
        background_save=false;
        protect_failed_save(groove_store.kind);
        groove_show(groove_store.read_failed || groove_read_error ? "READ ERROR" : "SAVE FAIL");
    }
}

static uint8_t groove_adjust(uint8_t value, int32_t delta, int lo, int hi)
{
    const int32_t next = (int32_t)value + delta;
    return (uint8_t)(next < lo ? lo : next > hi ? hi : next);
}


#if defined(MDMA_PANEL_LCD) || defined(TEST_AUTOSAVE)
enum { AUTOSAVE_SILENCE_MS=33000u };
static uint32_t autosave_quiet_at,autosave_serial,autosave_check;
static bool autosave_done_check;

static uint32_t autosave_fingerprint(uint8_t *work)
{
    return project_encode(work)?saved_fingerprint(work):0;
}
static void groove_autosave_boot(void)
{
    /* Keep the migration hold established by save_probe_boot(). */
    pending_single=restore_pending=restore_failed=false;
    uint8_t work[GROOVE_RECORD];
    autosave_hash=autosave_fingerprint(work);
    autosave_quiet_at=fm1_ms;autosave_serial=audio_activity_serial;
    autosave_done_check=false;
}
static void groove_autosave(void)
{
    if(safe_boot || autosave_suspended)return;
    const uint32_t now=fm1_ms, activity=audio_activity_serial;
    /* Synth silence alone cannot establish an idle flash window while
     * the station is filling the stereo ring. Start a fresh quiet period. */
#if MDMA_NETWORK
    bool streaming=save_radio_streaming() || creative_state()!=CREATIVE_LIVE;
#else
    bool streaming=false;
#endif
    if(streaming || !quiet() || fm1_in.notes || qa_running || activity!=autosave_serial){
        autosave_quiet_at=now;autosave_serial=activity;autosave_done_check=false;return;
    }
    if(now-autosave_quiet_at<AUTOSAVE_SILENCE_MS || !groove_save_ready || qa_save_pending ||
       mdma_store_pending(&groove_store) || (autosave_done_check && now-autosave_check<1000u))return;
    autosave_check=now;autosave_done_check=true;
    uint8_t *work=storage_wire;
    uint32_t hash=autosave_fingerprint(work);
    if(hash==autosave_hash)return;
    if(!project_encode(work))return;
    if(request_city_write(0,work,GROOVE_RECORD)){background_save=true;}
}
#endif
