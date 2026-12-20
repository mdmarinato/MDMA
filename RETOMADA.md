# MDMA accessibility preview

The [USB preview](docs/accessibility.md) is isolated from the current RC5 trial. Its internal build is labeled 0.8.6-rc6. The public test package stays on PR 29. Review RC5 feedback and obtain owner approval before staging RC7. Remove firmware/preview.sha256 during promotion.

## MDMA 0.8.6-rc5 handoff

[Draft PR 29](https://github.com/mdmarinato/MDMA/pull/29) · [Firmware and editor](downloads/v0.8.6-rc5/README.md) · [Software checks](docs/qualification.md) · [Device tests](docs/hardware.md)

**Status.** Stable firmware is 0.8.5. RC5 continues the unified RC3 branch. RC4 was used on a separate experimental branch. Keep the old packages pinned. Wait for the owner to test this exact image and approve publication.

- GLO and Advanced share the same scrolling list and OCT navigation. ALGORITHM selects a city in the four editing sections. The Bluetooth page shows session peers by short identifier.
- [Radio](docs/advanced.md#radio) hosts a local HTML page on demand. Keep the browser open to decode the file or station. Nightride and FIP worked with a Chromium test receiver. Full Radio redirected to HTML. Recheck its endpoint before promoting it.
- The pinned display setup now includes the Dinghy 0.6.1 fix. The two RC2 resets have no confirmed cause. Retest the MIDI and keyboard paths with Wi-Fi active, then check simultaneous USB recording and audio load on real hardware.

Run `make check`, `make quick` and `python3 firmware/build.py verify`. The host tests now include a TCP loopback test for Radio. Reproduce display navigation with the pinned FM-1 emulator using the commands in the [build guide](docs/build.md).
