/* SPDX-License-Identifier: GPL-3.0-only
 * Offline command-line harness for parser + compressed ingest. */
#include <stdio.h>
#include "ingest.h"
static RadioIngest radio;
static int drain(uint32_t epoch)
{
    uint8_t buf[113];size_t n;
    while((n=ri_peek(&radio,epoch,buf,sizeof buf))!=0){
        if(fwrite(buf,1,n,stdout)!=n||!ri_consume(&radio,epoch,n))return 0;
    }
    return 1;
}
int main(void)
{
    uint32_t epoch=ri_begin(&radio);
    uint8_t buf[137];size_t n;
    while((n=fread(buf,1,sizeof buf,stdin))!=0){
        size_t at=0;
        while(at<n){
            size_t got=ri_feed(&radio,epoch,buf+at,n-at);
            if(radio.http.state==RH_ERROR||radio.http.state==RH_REDIRECT||!got||!drain(epoch))return 1;
            at+=got;
        }
    }
    return ferror(stdin)||!ri_eof(&radio,epoch)||!drain(epoch)||fflush(stdout);
}
