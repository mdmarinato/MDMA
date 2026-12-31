/* SPDX-License-Identifier: GPL-3.0-only
 * Offline command-line harness for the same parser and ordinary split input. */
#include <stdio.h>
#include "http_stream.h"
static int write_body(void *arg,const uint8_t *p,size_t n)
{return fwrite(p,1,n,arg)==n;}
int main(void)
{
    RadioHttp h;rh_init(&h);
    uint8_t buf[137];size_t n;
    while((n=fread(buf,1,sizeof buf,stdin))!=0){
        size_t consumed=rh_feed(&h,buf,n,write_body,stdout);
        if(h.state==RH_ERROR||h.state==RH_REDIRECT||consumed!=n)return 1;
    }
    return ferror(stdin)||!rh_eof(&h)||fflush(stdout);
}
