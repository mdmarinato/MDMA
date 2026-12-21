/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include "plat.h"
#define APP_NAME "MDMA WI-FI"
#define APP_TAGLINE "WIRELESS AUDIO"
#define APP_SPLASH_RGB RGB(46, 221, 161)
#define APP_BLOCK 256u
#define APP_CANVAS_PX (240u * 28u)
#define APP_BIG_FONT FONT_M
#define APP_RESTART
#define APP_LOOP
#define APP_BLE_AT_BOOT 0
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_BLE, OBJ_WIFI, OBJ_NOBJ };
#define APP_STORE_MAP {0xD0000u, 0xDC000u, 0xDA000u, 0xD2000u}
int mdma_wifi_storage_error(void);
void app_init(void);
void app_render(int32_t *, uint32_t, uint32_t);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *, const char *);
void app_loop(void);
