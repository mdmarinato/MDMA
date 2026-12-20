# FM-1 radio headers

[MDMA adapter](mdma_radio.h) · [Beacon parser](../src/mdma_scan.h) · [Device checks](../../docs/hardware.md)

The build copies these files into Dinghy's HAL. The Wi-Fi front end shares radio calibration with Bluetooth. No Bluetooth service starts here. Use the default crystal and trim values from [bt_own.c](https://github.com/charlesvestal/fm1-base/blob/290bd39f75600e425d662f7c448562bc080bf5a1/device/bt_own.c). Keep the DMA buffer in low SRAM and the crystal ramp in RAM.

- [Felucca BSP, chip](https://github.com/hugelton/felucca-bsp/tree/033f8279df35af942973964fae01872be12759a1/chip) supplies fm1_ble.h, fm1_ble_rf.h and fm1_wifi.h under GPL-3.0-only OR MPL-2.0. MDMA uses the GPL option. The same directory supplies fm1_rf_cal.h and ble_rf_tables_v15.h (copied as ble_rf_tables.h) under [Apache 2.0](../notices/Apache-2.0.txt).
- [fm1-base, device](https://github.com/charlesvestal/fm1-base/blob/290bd39f75600e425d662f7c448562bc080bf5a1/device/fm1_wifi_wlc.h) supplies fm1_wifi_wlc.h under Apache 2.0.

All six upstream headers retain their original contents and notices.
