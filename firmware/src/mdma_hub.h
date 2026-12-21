/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>
/* HTTP is opt-in. Only the front panel can open the listener or choose a
 * preset. The phone fetches and decodes audio, never a URL on the FM-1. */
enum { HUB_BROWSER, HUB_NIGHTRIDE, HUB_FIP, HUB_ELECTRO, HUB_STOP, HUB_JAZZ, HUB_GROOVE, HUB_CHILL, HUB_RMF, HUB_DATAWAVE, HUB_BACKUP, HUB_COUNT };
#if MDMA_NETWORK
const uint8_t *hub_background(void);
int hub_snapshot(uint8_t *dst,unsigned capacity);
int hub_open(uint32_t ip);
void hub_close(void);
void hub_poll(uint32_t ip);
void hub_command(unsigned choice);
const char *hub_code(void);
const char *hub_title(void);
unsigned hub_revision(void);
int hub_active(void);
int hub_connected(void);
int hub_input(const uint8_t *ip,uint32_t length);
void hub_drain(void);
void hub_theme(unsigned prisma,uint16_t colour);
int hub_output(uint32_t ip,const uint8_t *data,uint32_t length);
void hub_audio(const uint8_t *data,uint32_t size);
#else
static inline int hub_active(void){return 0;}
static inline int hub_connected(void){return 0;}
static inline const char *hub_code(void){return "";}
static inline const char *hub_title(void){return "";}
static inline void hub_command(unsigned choice){(void)choice;}
#endif
