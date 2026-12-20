// SPDX-License-Identifier: GPL-3.0-only
// Host fixture for the target receive loop. Never copied into the firmware HAL.
enum { FM1_WIFI_RXWI=16, FM1_WIFI_RX_MAX=4088 };
static uint32_t radio_rx[1025];
static unsigned channel, reads, stops;
static bool init_ok;
static int32_t rx_length;
static bool radio_start(void){channel=1;return init_ok;}
static void radio_stop(void){stops++;}
static void fm1_wifi_set_channel(unsigned value){channel=value;}
static int32_t fm1_wifi_rx(uint32_t *buf,unsigned max)
{
    assert(buf==radio_rx && max==FM1_WIFI_RX_MAX);
    reads++;
    return rx_length;
}
static unsigned fm1_wifi_rx_mpdu_len(const uint8_t *p){return p[2];}
static int8_t fm1_wifi_rx_rssi(const uint8_t *p){return (int8_t)p[8];}
