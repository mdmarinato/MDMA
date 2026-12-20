// SPDX-License-Identifier: GPL-3.0-only
#include <stdint.h>
#include <stdbool.h>
#include <assert.h>
#include <stdio.h>
#define MDMA_TARGET
static uint32_t fm1_ms;
#include "../src/mdma_scan.h"

int main(void)
{
    scan_start();
    assert(scan.state==SCAN_ERROR && !reads && !stops);
    init_ok=true;
    scan_start();
    uint8_t *rx=(uint8_t *)radio_rx+4;
    rx[2]=41;
    rx[8]=(uint8_t)-42;
    uint8_t *b=rx+FM1_WIFI_RXWI;
    b[0]=0x80;
    b[37]=3;
    b[38]='F';b[39]='M';b[40]='1';
    rx_length=FM1_WIFI_RXWI+40;
    scan_tick(true);
    assert(!scan.count && reads==4);
    rx_length++;
    scan_tick(true);
    assert(reads==8 && scan.count==1 && scan.list[0].signal==-42);
    assert(scan.list[0].channel==1 && scan.list[0].ssid[2]=='1');
    rx_length=0;
    fm1_ms+=180;
    scan_tick(true);
    assert(channel==2 && reads==9);
    scan_tick(false);scan_tick(false);
    assert(stops==1 && scan.state==SCAN_IDLE && reads==9);
    scan_start();
    rx_length=-1;
    scan_tick(true);
    assert(stops==2 && scan.state==SCAN_ERROR && !scan.count);
    rx_length=0;
    scan_start();
    for(unsigned ch=1;ch<=13;ch++){
        assert(channel==ch);
        fm1_ms+=180;
        scan_tick(true);
    }
    assert(scan.state==SCAN_DONE && stops==3 && !scan.count);
    puts("Scan RX bounds, channel timing, cancellation and DMA error recovery passed");
}
