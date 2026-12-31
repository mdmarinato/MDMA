// SPDX-License-Identifier: GPL-3.0-only
#pragma once
/* Foreground producer runs under plat_lock; BLE IRQ consumes. No through/echo.
 * The receiver must clear its BLE-owned notes when the subscription/link ends.
 * On overflow discard queued data and send CC123 for each channel already sent,
 * before accepting more events. Never carry a stale event into another link. */
enum { LE_TX_QUEUE = 16 };
struct le_tx_event { uint32_t packet, ms; };
static struct le_tx_event le_tx_events[LE_TX_QUEUE];
static volatile uint32_t le_tx_write, le_tx_read;
static uint16_t le_tx_channels, le_tx_recovery;
static uint32_t le_tx_recovery_ms;
static volatile uint8_t le_tx_ready;
static volatile uint32_t le_tx_epoch;
static uint8_t le_tx_clock,le_tx_stop;

static void le_tx_state(int ready)
{
    if (ready == le_tx_ready) return;
    le_tx_ready = !!ready;
    ++le_tx_epoch;
    le_tx_clock=le_tx_stop=0;
    le_tx_read = le_tx_write = 0;
    le_tx_channels = le_tx_recovery = 0;
}

static void le_tx_panic(uint32_t ms)
{
    le_tx_read=le_tx_write;
    le_tx_recovery|=le_tx_channels;
    le_tx_channels=0;
    le_tx_stop|=le_tx_clock;
    le_tx_clock=0;
    le_tx_recovery_ms=ms;
    ++le_tx_epoch;
}

static int le_tx_send(uint8_t st,uint8_t note,uint8_t velocity,uint32_t ms)
{
    const unsigned kind=st>>4;
    const int realtime=st==0xfa || st==0xf8 || st==0xfc;
    if(!le_tx_ready || le_tx_recovery || le_tx_stop ||
       (!realtime && kind!=8 && kind!=9 && !(kind==11 && note==7)) || note>127 || velocity>127)return 0;
    const uint32_t w=le_tx_write;
    if(w-le_tx_read==LE_TX_QUEUE){le_tx_panic(ms);return 0;}
    le_tx_events[w&(LE_TX_QUEUE-1)]=(struct le_tx_event){
        (realtime?0x0fu:kind)|(uint32_t)st<<8|(uint32_t)note<<16|(uint32_t)velocity<<24,ms};
    RING_PUBLISH();
    le_tx_write=w+1;
    return 1;
}

static void le_tx_note(uint8_t st,uint8_t note,uint8_t velocity,uint32_t ms)
{
    if((st>>4)==8 || (st>>4)==9)(void)le_tx_send(st,note,velocity,ms);
}

/* Local fader only. Keep half the queue for clock and note releases. */
static void le_tx_volume(unsigned layer,uint8_t level,uint32_t ms)
{
    if(layer<6 && le_tx_write-le_tx_read<LE_TX_QUEUE/2)
        (void)le_tx_send(0xb0u|layer,7,level,ms);
}

static unsigned le_tx_recovery_channel(void)
{
    unsigned ch = 0;
    while (!(le_tx_recovery & (1u << ch))) ++ch;
    return ch;
}

static int le_tx_peek(uint32_t *pkt, uint32_t *ms)
{
    if (!le_tx_ready) return 0;
    if(le_tx_stop){*pkt=0xfc0fu;*ms=le_tx_recovery_ms;return 1;}
    if (le_tx_recovery) {
        *pkt = 0x0bu | ((0xb0u | le_tx_recovery_channel()) << 8) | (123u << 16);
        *ms = le_tx_recovery_ms;
        return 1;
    }
    if (le_tx_read == le_tx_write) return 0;
    RING_PUBLISH();
    const struct le_tx_event *event = &le_tx_events[le_tx_read & (LE_TX_QUEUE - 1)];
    *pkt = event->packet;
    *ms = event->ms;
    return 1;
}

static void le_tx_pop(void)
{
    if (!le_tx_ready) return;
    if(le_tx_stop){le_tx_stop=0;return;}
    if (le_tx_recovery) {
        le_tx_recovery &= ~(1u << le_tx_recovery_channel());
        return;
    }
    const uint32_t r = le_tx_read;
    if (r == le_tx_write) return;
    const uint8_t st=le_tx_events[r&(LE_TX_QUEUE-1)].packet>>8;
    if(st==0xfa)le_tx_clock=1;
    else if(st==0xfc)le_tx_clock=0;
    else if((st&0xe0)==0x80)le_tx_channels|=1u<<(st&15u);
    RING_PUBLISH();
    le_tx_read = r + 1;
}
