// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>
#if MDMA_BLE_INTEROP_LAB
enum { MDMA_BLE_SESSION_END=-3 };
#endif
#ifdef MDMA_RADIO
int mdma_ble_enable(int on);
int mdma_ble_enabled(void);
uint32_t mdma_ble_overflows(void);
int mdma_ble_connected(void);
int mdma_ble_get(uint8_t *st,uint8_t *d1,uint8_t *d2);
#if MDMA_BLE_INTEROP_LAB
void mdma_ble_note(uint8_t st,uint8_t note,uint8_t velocity);
void mdma_ble_volume(unsigned layer,uint8_t level);
int mdma_ble_tx_ready(void);
uint32_t mdma_ble_tx_epoch(void);
int mdma_ble_realtime(uint8_t st,uint32_t ms);
void mdma_ble_clock_abort(void);
#endif
#else
#if MDMA_BLE_INTEROP_LAB
static inline void mdma_ble_volume(unsigned layer,uint8_t level){(void)layer;(void)level;}
static inline void mdma_ble_note(uint8_t st,uint8_t note,uint8_t velocity)
{(void)st;(void)note;(void)velocity;}
#endif
static inline int mdma_ble_enable(int on){return on?-1:0;}
static inline int mdma_ble_enabled(void){return 0;}
static inline uint32_t mdma_ble_overflows(void){return 0;}
static inline int mdma_ble_connected(void){return 0;}
static inline int mdma_ble_get(uint8_t *st,uint8_t *d1,uint8_t *d2)
{(void)st;(void)d1;(void)d2;return 0;}
#endif
