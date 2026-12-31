/* SPDX-License-Identifier: GPL-3.0-only
 * Native preset metadata from the existing instrument's browser choices.
 * Never contacts an external station; these names/URLs alone do not
 * imply MP3/TLS compatibility, availability or authorization to fetch. */
#ifndef MDMA_NATIVE_STATION_CATALOG_H
#define MDMA_NATIVE_STATION_CATALOG_H
#include "mdma_hub.h"
#include "station_url.h"
typedef struct {unsigned choice;const char *label,*url;} NativePreset;
#ifdef MDMA_NATIVE_ISOLATED_BENCH
/* An opt-in isolated candidate has no public native choices and may start
 * only this reserved DNS name/path. DNS, UTC, CA and RX gates remain. */
#define NSC_FIXTURE_URL "https://radio.fixture.test/fixture.mp3"
enum { NSC_FIXTURE_CHOICE=HUB_COUNT+1 };
static const NativePreset native_presets[]={
    {NSC_FIXTURE_CHOICE,"Isolated test signal",NSC_FIXTURE_URL}
};
static inline int nsc_fixture_url(const char *url,size_t n)
{return url&&n==sizeof NSC_FIXTURE_URL-1&&!memcmp(url,NSC_FIXTURE_URL,n);}
#else
static const NativePreset native_presets[]={
#include "station_presets.inc"
};
#endif
enum { NSC_COUNT=sizeof native_presets/sizeof native_presets[0] };
static inline const NativePreset *nsc_by_index(unsigned index)
{return index<NSC_COUNT?&native_presets[index]:0;}
static inline const NativePreset *nsc_by_choice(unsigned choice)
{
    for(unsigned i=0;i<NSC_COUNT;i++)if(native_presets[i].choice==choice)return &native_presets[i];
    return 0;
}
#endif
