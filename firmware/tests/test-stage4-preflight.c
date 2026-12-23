/* SPDX-License-Identifier: GPL-3.0-only */
/* Test the current native decoder without applying or writing a restore. */
#define main panel_suite
#include "test-panel.c"
#undef main

int main(void)
{
    panel_defaults();memset(flash,255,sizeof flash);
    save_probe_boot();groove_autosave_boot();
    unsigned before=erases;
    uint8_t legacy[GROOVE_RECORD],project[GROOVE_RECORD],bad[GROOVE_RECORD],same[GROOVE_RECORD];
    groove_encode(legacy);
    assert(project_encode(project));
    assert(!memcmp(legacy,"MGR6",4) && !memcmp(project,"MGR7",4));
    assert(project_load(legacy,sizeof legacy,false));
    assert(project_load(project,sizeof project,false));
    for(unsigned n=0;n<2;n++){
        const uint8_t *wire=n?project:legacy;
        assert(!project_load(wire,GROOVE_RECORD-1,false));
        memcpy(bad,wire,sizeof bad);bad[0]='X';
        assert(!project_load(bad,sizeof bad,false));
        /* Correct CRC is insufficient: invalid active city is rejected. */
        memcpy(bad,wire,sizeof bad);bad[4]=CITY_COUNT;
        assert(mdma_crc32(bad,sizeof bad)!=mdma_crc32(wire,GROOVE_RECORD));
        assert(!project_load(bad,sizeof bad,false));
    }
    assert(project_encode(same) && !memcmp(same,project,sizeof same));
    assert(erases==before && !mdma_store_pending(&groove_store));
    for(unsigned i=0;i<sizeof flash;i++)assert(flash[i]==255);
    puts("Read-only native preflight fixture: MGR6/MGR7 accepted; short length, signature and city corruption rejected; project and flash unchanged.");
}
