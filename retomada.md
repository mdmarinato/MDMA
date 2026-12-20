# Resume MDMA · native Advanced

[RC4 firmware](downloads/v0.8.6-rc4/mdma-0.8.6-rc4.fwsc) · [Checksum](downloads/v0.8.6-rc4/SHA256SUMS) · [Controls](docs/controls.md) · [Advanced](docs/advanced.md) · [Hardware](docs/hardware.md)

## Exact stopping point

Continue on `dev/native-advanced`. Run `make resume`, `make check`, `make quick` and `make verify`. Stable stays at 0.8.5. No release or hardware sign-off.

- **c4bfd0c · RC4** adds GLO → ADVANCED → WI-FI. [Scanner](firmware/src/mdma_scan.h) · [HAL and sources](firmware/radio/README.md) · [Tests](firmware/tests/test-advanced.c). Opening leaves playback alone. Stop with OCT+, then scan with OCT+. OCT- cancels or returns. SELECT browses results. No association or credentials.
- Application 294,696 / 581,564 bytes, data+BSS 65,336 / 98,304 bytes, pool 157,664 / 344,064 bytes. The emulator reports RADIO ERROR twice and returns safely. Both skins passed the timed LCD tour. The verified rebuild matched the checksum and 2,740 panel and help frames passed layout checks. Physical reception is unverified. See [qualification](docs/qualification.md).
- [RC3](downloads/v0.8.6-rc3/README.md) is the native USB baseline. [RC2](downloads/v0.8.6-rc2/mdma-0.8.6-rc2.fwsc) has separate Bluetooth and Wi-Fi runtimes. Keep them as references. Never reintroduce a launcher or a reboot for navigation.

## Next implementation

1. Run the [FM-1 checklist](docs/hardware.md). If initialization fails, separate SPI, baseband, VCO, trim and DMA errors in radio_start and scan_tick. Check the crystal defaults, watchdog, IRQ timing and low SRAM. Verify repeated scans, cancellation and audio after exit. Then port the password keyboard, association, DHCP and disconnect from firmware/advanced/wifi into the current session. Never persist or log credentials by default.
2. Keep the instrument session, selected city, edits, layer and skin. Use SELECT to browse, OCT+ to enter or confirm, OCT- to cancel or return. SEL is a separate button. Use the printed labels in [Controls](docs/controls.md). Permit a confirmed SAVE-style stop for heavy operations. Never reboot to open or leave a tab.
3. The own network stack has UDP and DHCP but no TCP or DNS. Evaluate a bounded TCP/IP implementation and TLS with device authentication. The SDK lwIP radio build has a separate RAM layout and coexistence limits. Measure flash, stack and audio deadlines before choosing it. Validate A2DP source SBC, sink and BLE MIDI separately. Simultaneous RX/TX and Wi-Fi need hardware evidence. See [Audio Router](https://github.com/maxravedj/fm1-audio-router/tree/db71f370aa3b327e298b818855ba952dd3b9948f) and [fm1-radio](https://github.com/charlesvestal/fm1-radio) for receiver and streaming references. Start with one MP3 stream, bounded buffering and reconnect. Check Spotify device SDK eligibility separately.
4. Use the owner's Cardputer ADV Launcher 3.0.0 reference for interaction only. Start Hub on demand, offer station or temporary access point, show progress, local URL, per-session pairing and an explicit stop action. Use MDMA splash colors, Prisma and Classic surfaces and the active city accent. English, concise links, mobile and desktop. Do not publish the source HTML, photos, LAN details or credentials.
5. Build authenticated read-only device status and firmware audit first. Then add City Designer, project export, validated imports, files, backgrounds, storage inventory and app management. Use bounded chunks, checksums, session expiry and on-device confirmation for writes. Keep arbitrary flash access disabled. Check the [storage overlap](docs/fm1-ecosystem.md) before allocating space. Require verified packages, interruption recovery and rollback for OTA. Applying a firmware update is separate from menu navigation.
6. Test both skins, all six layers, USB audio and MIDI, safe boot, power loss, save isolation and sustained playback. Lead public pages with firmware downloads, checksums and installation. Browser tools are optional.

## Public repository work

[MDMA #31](https://github.com/mdmarinato/MDMA/pull/31) · [ADV-emu #21](https://github.com/mdmarinato/adv-emu/pull/21) · [Circuit2DSP #85](https://github.com/mdmarinato/circuit2dsp/pull/85) · [freeforge #27](https://github.com/mdmarinato/freeforge/pull/27) · [littleseed #26](https://github.com/mdmarinato/littleseed/pull/26)
