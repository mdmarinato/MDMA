# Resume MDMA · native Advanced

[RC3 firmware](downloads/v0.8.6-rc3/mdma-0.8.6-rc3.fwsc) · [Checksum](downloads/v0.8.6-rc3/SHA256SUMS) · [Controls](docs/controls.md) · [Advanced](docs/advanced.md) · [Hardware](docs/hardware.md)

## Exact stopping point

Continue on `dev/native-advanced`. Run `make resume`, `make check`, `make quick` and `make verify`. Check GitHub before merging [stable docs #31](https://github.com/mdmarinato/MDMA/pull/31) or the older [RC1 draft #29](https://github.com/mdmarinato/MDMA/pull/29). Stable is 0.8.5. No release approval or physical sign-off.

- **be5e557 · RC3** is the latest compiled native build. It removes the secondary images and restart dispatcher from the build. Ten Advanced pages return to the same row. The FILES page uses City Designer USB MIDI. Opening it leaves transport alone. OCT+ stops playback for a saved read or restore. Leaving does not automatically restart transport. This is project transfer only.
- **3de75ae · RC2** is the last [combined test image](downloads/v0.8.6-rc2/mdma-0.8.6-rc2.fwsc). Its Bluetooth receiver and Wi-Fi UDP listener require separate runtimes. RC3 deliberately excludes them pending a real port. Preserve RC2 as the reference and rollback for those tests. Never restore the launcher as a substitute for native integration.
- RC3 uses 275,328 / 581,564 application bytes, 59,520 / 98,304 data+BSS bytes and 157,664 / 344,064 pool bytes. Moving repeating melody rows to flash freed 126,464 pool bytes. Compare audio with RC2 before shipping. The RC2 timing report does not qualify RC3.
- The code stops before Wi-Fi driver integration. The upstream sources were reviewed only. No network server, Bluetooth transport, Wi-Fi file manager, radio, Spotify Connect, app installer, custom backgrounds or wireless updater is operational in RC3.

## Next implementation

1. Start with a native 2.4 GHz Wi-Fi scan from GLO → ADVANCED. Use [fm1-base](https://github.com/charlesvestal/fm1-base/tree/290bd39f75600e425d662f7c448562bc080bf5a1) and its pinned [BSP](https://github.com/hugelton/felucca-bsp/tree/033f8279df35af942973964fae01872be12759a1). Inspect device/radio.c, bt_own.c, wifi_own.c and include/plat.h. Reconcile clocks, IRQs, low DMA addresses, watchdog, radio calibration, audio scheduling and flash ownership with Dinghy. Reuse the keyboard and scan logic in firmware/advanced/wifi/app.c. Keep networking outside the audio interrupt. Prove scan, cancel, join, DHCP, disconnect and repeated return on a backed-up FM-1 before enabling writes.
2. Keep the instrument session, selected city, edits, layer and skin. Use SELECT to browse, OCT+ to enter or confirm, OCT- to cancel or return. SEL is a separate button. Use the printed labels in [Controls](docs/controls.md). Permit a confirmed SAVE-style stop for heavy operations. Never reboot to open or leave a tab.
3. The own network stack has UDP and DHCP but no TCP or DNS. Evaluate a bounded TCP/IP implementation and TLS with device authentication. The SDK lwIP radio build has a separate RAM layout and coexistence limits. Measure flash, stack and audio deadlines before choosing it. Validate A2DP source SBC, sink and BLE MIDI separately. Simultaneous RX/TX and Wi-Fi need hardware evidence. See [Audio Router](https://github.com/maxravedj/fm1-audio-router/tree/db71f370aa3b327e298b818855ba952dd3b9948f) and [fm1-radio](https://github.com/charlesvestal/fm1-radio) for receiver and streaming references. Start with one MP3 stream, bounded buffering and reconnect. Check Spotify device SDK eligibility separately.
4. Use the owner's Cardputer ADV Launcher 3.0.0 reference for interaction only. Start Hub on demand, offer station or temporary access point, show progress, local URL, per-session pairing and an explicit stop action. Use MDMA splash colors, Prisma and Classic surfaces and the active city accent. English, concise links, mobile and desktop. Do not publish the source HTML, photos, LAN details or credentials.
5. Build authenticated read-only device status and firmware audit first. Then add City Designer, project export, validated imports, files, backgrounds, storage inventory and app management. Use bounded chunks, checksums, session expiry and on-device confirmation for writes. Keep arbitrary flash access disabled. Check the [storage overlap](docs/fm1-ecosystem.md) before allocating space. Require verified packages, interruption recovery and rollback for OTA. Applying a firmware update is separate from menu navigation.
6. Test both skins, all six layers, USB audio and MIDI, safe boot, power loss, save isolation and sustained playback. Lead public pages with firmware downloads, checksums and installation. Browser tools are optional.

## Public repository work

[MDMA #31](https://github.com/mdmarinato/MDMA/pull/31) · [ADV-emu #21](https://github.com/mdmarinato/adv-emu/pull/21) · [Circuit2DSP #85](https://github.com/mdmarinato/circuit2dsp/pull/85) · [freeforge #27](https://github.com/mdmarinato/freeforge/pull/27) · [littleseed #26](https://github.com/mdmarinato/littleseed/pull/26)

All 12 checks passed on the documentation PRs at handoff. The eight release descriptions are proposed copy. Published releases were left unchanged.
