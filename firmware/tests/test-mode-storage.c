/* SPDX-License-Identifier: GPL-3.0-only */
/* Compile against the patched fm1-base source, in both storage variants. */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_BLE, OBJ_EXTRA, OBJ_NOBJ };
#define APP_STORE_MAP {0xD4000u,0xDC000u,0xDA000u,0xD8000u}
static uint32_t intro_word=0xffffffffu;
#define MDMA_STARTUP_WORD intro_word
#include "../src/mdma_preferences.h"
static GlobalPreferences settings;
#define MDMA_GLOBAL_PREFS settings
#include "storage.c"

static uint8_t flash[1u<<20];
static unsigned erases;
static int cut=-1,read_fault=-1;
static int st_erase(uint32_t at)
{
    assert(at>=0xd0000 && at<0xe0000 && !(at&4095));
    ++erases;
    memset(flash+at,255,4096);
    return 0;
}
static int st_prog(uint32_t at,const void *src,uint32_t n)
{
    assert(at>=0xd0000 && at+n<=0xe0000);
    if(cut==0)return -1;
    if(cut>0)--cut;
    for (unsigned i=0;i<n;i++)flash[at+i]&=((const uint8_t *)src)[i];
    return 0;
}
static int st_read(uint32_t at,void *dst,uint32_t n)
{
    assert(at>=0xd0000 && at+n<=0xe0000);
    if(read_fault==0){read_fault=-1;return -1;}
    if(read_fault>0)--read_fault;
    memcpy(dst,flash+at,n);
    return 0;
}
int main(void)
{
    memset(flash,255,sizeof flash);
    char data[4]={0};
    assert(st_save(OBJ_NOBJ,"bad",4)!=0 && !erases);
    flash[0xd4fff]=0;
    assert(st_save(OBJ_SETTINGS,"bad",4)!=0 && !erases && !flash[0xd4fff]);
    flash[0xd4fff]=255;
    assert(!st_save(OBJ_SETTINGS,"one",4));
    flash[0xd5001]=1;
    assert(st_save(OBJ_SETTINGS,"bad",4)!=0 && erases==1);
    assert(st_load(OBJ_SETTINGS,data,4)==4 && !memcmp(data,"one",4));
    flash[0xd5001]=255;
    assert(!st_save(OBJ_SETTINGS,"two",4));
    assert(!st_save(OBJ_SETTINGS,"tri",4));
    assert(st_load(OBJ_SETTINGS,data,4)==4 && !memcmp(data,"tri",4));
    unsigned before=erases;
    for(int i=0;i<4;i++){
        read_fault=i;
        assert(st_save(OBJ_SETTINGS,"bad",4)!=0 && erases==before);
        assert(st_load(OBJ_SETTINGS,data,4)==4 && !memcmp(data,"tri",4));
    }
    /* Cut before the ownership marker, payload and commit. Retrying a
     * private interrupted save must work without erasing an unknown copy. */
    for(int i=0;i<3;i++){
        cut=i;
        assert(st_save(OBJ_SETTINGS,"new",4)!=0);
        cut=-1;
        assert(st_load(OBJ_SETTINGS,data,4)==4 && !memcmp(data,"tri",4));
    }
    assert(!st_save(OBJ_SETTINGS,"new",4));
    assert(st_load(OBJ_SETTINGS,data,4)==4 && !memcmp(data,"new",4));
    memcpy(flash+0xda000,flash+0xd5000,4096);
    before=erases;
    assert(st_save(OBJ_BLE,"bad",4)!=0 && erases==before);
    /* Match the router's three-page EQ and dynamics bank. */
    uint8_t bank[522], loaded[522];
    memset(bank,0x57,sizeof bank);
    assert(!st_save(OBJ_EXTRA,bank,sizeof bank));
    for(int i=0;i<5;i++){
        bank[521]=0x62;
        cut=i;
        assert(st_save(OBJ_EXTRA,bank,sizeof bank)!=0);
        cut=-1;
        assert(st_load(OBJ_EXTRA,loaded,sizeof loaded)==sizeof loaded);
        bank[521]=0x57;
        assert(!memcmp(loaded,bank,sizeof bank));
    }
    bank[521]=0x62;
    assert(!st_save(OBJ_EXTRA,bank,sizeof bank));
    assert(st_load(OBJ_EXTRA,loaded,sizeof loaded)==sizeof loaded);
    assert(!memcmp(loaded,bank,sizeof bank));
    st_hdr_t h;
    intro_word=0x4453512bu;
    for(int i=0;i<5;i++){
        cut=i;
        assert(st_save(OBJ_EXTRA,bank,sizeof bank)!=0);
        cut=-1;
        assert(st_current(OBJ_EXTRA,&h)>=0 && h.rsv[0]==0xffffffffu);
    }
    assert(!st_save(OBJ_EXTRA,bank,sizeof bank));
    assert(st_current(OBJ_EXTRA,&h)>=0 && h.rsv[0]==intro_word);
    assert(st_load(OBJ_EXTRA,loaded,sizeof loaded)==sizeof loaded && !memcmp(bank,loaded,sizeof bank));
    intro_word=MDMA_PREF_TAG|299u;
    settings.skin=2;settings.cc[0]=128;
    for(int i=0;i<6;i++){
        cut=i;
        assert(st_save(OBJ_EXTRA,bank,sizeof bank)!=0);
        cut=-1;
        assert(st_current(OBJ_EXTRA,&h)>=0 && h.rsv[0]==0x4453512bu);
    }
    assert(!st_save(OBJ_EXTRA,bank,sizeof bank));
    int slot=st_current(OBJ_EXTRA,&h);
    assert(slot>=0 && h.rsv[0]==intro_word);
    uint32_t base=st_sector(OBJ_EXTRA,slot)+MDMA_PREF_OFFSET;
    assert(!memcmp(flash+base,&settings,sizeof settings));
    flash[base]^=1;
    assert(st_current(OBJ_EXTRA,&h)==1-slot && h.rsv[0]==0x4453512bu);
    assert(st_load(OBJ_EXTRA,loaded,sizeof loaded)==sizeof loaded && !memcmp(bank,loaded,sizeof bank));
    intro_word=MDMA_PREF_V2_TAG|((2u<<11)|(2u<<9)|299u);
    assert(!st_save(OBJ_EXTRA,bank,sizeof bank));
    slot=st_current(OBJ_EXTRA,&h);
    assert(slot>=0 && h.rsv[0]==intro_word);
    base=st_sector(OBJ_EXTRA,slot)+MDMA_PREF_OFFSET;
    assert(!memcmp(flash+base,&settings,sizeof settings));
    flash[base]^=1;
    assert(st_current(OBJ_EXTRA,&h)==1-slot && h.rsv[0]==0x4453512bu);
    puts("Advanced settings blocked foreign sectors and read failures, then recovered interrupted writes.");
}
