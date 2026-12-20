/* SPDX-License-Identifier: GPL-3.0-only */
/* Compile against the patched fm1-base source, in both storage variants. */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_BLE, OBJ_EXTRA, OBJ_NOBJ };
#define APP_STORE_MAP {0xD4000u,0xDC000u,0xDA000u,0xD8000u}
#include "storage.c"

static uint8_t flash[1u<<20];
static unsigned erases;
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
    memcpy(flash+at,src,n);
    return 0;
}
static int st_read(uint32_t at,void *dst,uint32_t n)
{
    assert(at>=0xd0000 && at+n<=0xe0000);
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
    puts("Advanced settings refused foreign sectors and rotated a private pair.");
}
