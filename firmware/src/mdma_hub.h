/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>
/* HTTP is opt-in. Only the front panel can open the listener or choose a
 * preset. The phone fetches and decodes audio, never a URL on the FM-1. */
enum { HUB_BROWSER, HUB_NIGHTRIDE, HUB_FIP, HUB_ELECTRO, HUB_STOP, HUB_JAZZ, HUB_GROOVE, HUB_CHILL, HUB_RMF, HUB_DATAWAVE, HUB_BACKUP, HUB_COUNT };
enum { HUB_SEARCH_IDLE,HUB_SEARCH_WAIT,HUB_SEARCH_READY,HUB_SEARCH_FAILED };
enum { HUB_QUERY_MAX=24,HUB_STATION_MAX=6,HUB_STATION_WIDTH=22 };
#if MDMA_NETWORK
int hub_search_start(const char *query);
void hub_search_cancel(void);
unsigned hub_search_status(void);
unsigned hub_search_count(void);
unsigned hub_search_total(void);
const char *hub_search_label(unsigned row);
int hub_search_pick(unsigned row);
extern volatile unsigned mdma_radio_level,mdma_radio_peak;
const uint8_t *hub_background(void);
const uint8_t *hub_saver_background(void);
int hub_snapshot(uint8_t *dst,unsigned capacity);
int hub_open(uint32_t ip);
void hub_close(void);
void hub_poll(uint32_t ip);
void hub_command(unsigned choice);
int hub_play_toggle(void);
int hub_paused(void);
const char *hub_code(void);
const char *hub_title(void);
unsigned hub_revision(void);
int hub_active(void);
int hub_connected(void);
int hub_input(const uint8_t *ip,uint32_t length);
void hub_drain(void);
void hub_theme(unsigned skin,uint16_t colour);
int hub_output(uint32_t ip,const uint8_t *data,uint32_t length);
#ifdef MDMA_NATIVE_TCP_LAB
/* Exclusive native TCP443 owner of the existing lwIP stack and RX queue.
 * The driver must validate/decrypt the station frame and next hop. */
typedef int (*HubNativeSend)(void *,uint32_t,const uint8_t *,uint32_t);
int hub_native_open(uint32_t local,uint32_t mask,uint32_t gateway,uint32_t remote,
                    uint16_t local_port,HubNativeSend send,void *ctx);
int hub_native_active(void);
int hub_native_input(const uint8_t *ip,uint32_t length);
void hub_native_poll(uint32_t ip);
void hub_native_close(void);
#endif
void hub_audio(const uint8_t *data,uint32_t size);
#else
static inline int hub_search_start(const char *query){(void)query;return 0;}
static inline void hub_search_cancel(void){}
static inline unsigned hub_search_status(void){return HUB_SEARCH_IDLE;}
static inline unsigned hub_search_count(void){return 0;}
static inline unsigned hub_search_total(void){return 0;}
static inline const char *hub_search_label(unsigned row){(void)row;return "";}
static inline int hub_search_pick(unsigned row){(void)row;return 0;}
static inline int hub_active(void){return 0;}
static inline int hub_connected(void){return 0;}
static inline const char *hub_code(void){return "";}
static inline const char *hub_title(void){return "";}
static inline void hub_command(unsigned choice){(void)choice;}
static inline int hub_play_toggle(void){return 0;}
static inline int hub_paused(void){return 0;}
#endif
