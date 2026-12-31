/* SPDX-License-Identifier: GPL-3.0-only */
#include "station_catalog.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
#ifdef MDMA_NATIVE_ISOLATED_BENCH
    assert(NSC_COUNT==1);
    const unsigned choices[]={NSC_FIXTURE_CHOICE};
    assert(nsc_fixture_url(NSC_FIXTURE_URL,sizeof NSC_FIXTURE_URL-1));
    assert(!nsc_fixture_url(0,0)&&!nsc_fixture_url(NSC_FIXTURE_URL,sizeof NSC_FIXTURE_URL));
    const char wrong[]="https://radio.fixture.test/fixture.mp3?extra=1";
    assert(!nsc_fixture_url(wrong,sizeof wrong-1));
    assert(!nsc_by_choice(HUB_NIGHTRIDE)&&!nsc_by_choice(HUB_FIP)&&!nsc_by_choice(HUB_RMF));
#else
    assert(NSC_COUNT==8);
    const unsigned choices[]={HUB_NIGHTRIDE,HUB_FIP,HUB_ELECTRO,HUB_JAZZ,HUB_GROOVE,HUB_CHILL,HUB_RMF,HUB_DATAWAVE};
#endif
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
#ifdef MDMA_NATIVE_ISOLATED_BENCH
    puts("isolated profile: one exact reserved fixture, all public native choices and altered URLs refused");
#else
    puts("eight existing Hub station presets parse locally; browser/stop/backup/search are not stations; no stream fetched");
#endif
}
