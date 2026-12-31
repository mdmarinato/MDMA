/* SPDX-License-Identifier: GPL-3.0-only */
#include "station_catalog.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
    assert(NSC_COUNT==8);
    const unsigned choices[]={HUB_NIGHTRIDE,HUB_FIP,HUB_ELECTRO,HUB_JAZZ,HUB_GROOVE,HUB_CHILL,HUB_RMF,HUB_DATAWAVE};
    for(unsigned i=0;i<NSC_COUNT;i++){
        const NativePreset *p=nsc_by_index(i);
        assert(p&&p->choice==choices[i]&&p==nsc_by_choice(choices[i])&&strlen(p->label)<=22);
        StationEndpoint e;
        assert(nsu_parse(&e,p->url,strlen(p->url))==NSU_OK);
        /* Existing wire request framing overhead is <100 bytes. Keep
         * catalog endpoints comfortably inside the 512 byte request. */
        assert(strlen(e.host)+strlen(e.path)+100<512);
    }
    assert(!nsc_by_index(NSC_COUNT)&&!nsc_by_choice(HUB_BROWSER)&&!nsc_by_choice(HUB_STOP)&&
        !nsc_by_choice(HUB_BACKUP)&&!nsc_by_choice(HUB_COUNT)&&!nsc_by_choice(UINT32_MAX));
    puts("eight existing Hub station presets parse locally; browser/stop/backup/search are not stations; no stream fetched");
}
