# FM-1 ecosystem review

[Release priorities](release-review.md) · [Advanced modes](advanced.md) · [Source and licenses](../firmware/notices/README.md)

This review screened 217 public repositories under charlesvestal, including forks, by name, description, topics and available README text. The table covers 21 matches. Source review focused on the runtime, radio, screen reader, RAM tools, dock and sampler paths relevant to MDMA. The resource index was screened as a catalog. These are engineering choices for MDMA, without physical validation of other projects.

## Wireless startup and Dinghy review for RC8

- [FM1 Radio](https://github.com/charlesvestal/fm1-radio) reports unreliable memory reads under Wi-Fi load on some units. The [pinned FM-1 board support code](https://github.com/maxravedj/fm1-audio-router/blob/db71f370aa3b327e298b818855ba952dd3b9948f/src/bsp/chip/fm1_sys.h) documents the stock V15 supply settings. [MDMA](../firmware/src/mdma_radio_power.h) now requests those settings before wireless startup. See [test evidence and limitations](qualification.md).
- MDMA keeps the Dinghy 0.6.1 display initialization and existing flash support. The newer [Dinghy VIBE LINK module](https://github.com/zvenson/dinghy/blob/14cda7a85d867d9fce7fdc1359b811866cad360e/firmware/src/kit_link.h) maps FM-1 keys, buttons and encoders to VIBE FM over USB MIDI. ON retains local sound. CONTROL dedicates the panel to the external instrument. RC8 leaves that optional mapping out to preserve the current panel shortcuts.

## Radio and upstream review for RC5

- [Dinghy 0.6.1](https://github.com/zvenson/dinghy/commit/db6625d25f5f94ae244c4f013251126c68649007) supplies the newer display sequence. The existing clock, USB capture, MIDI and save paths remain in place. The [V14 clarification](https://github.com/m-vave/fm1_open/commit/6f3cc6cc) describes callback context and buffer lifetime. MDMA processes MIDI in the foreground and stages backup data before releasing the transport buffer.
- [Launcher](https://github.com/bmorcelli/Launcher/tree/main/webUi) informed the embedded page approach. The FM-1 serves one self-contained document on demand, with no file manager, OTA route or background discovery.
- [OpenRadio](https://github.com/raj-khan/openradio) informed station search through Radio Browser. [Open Radio for ESP32](https://github.com/fiedoruk/esp32ai-me-open-radio) informed device-side selection. The [Full Radio player](https://github.com/fullmultimidia-creator/full-radio-player) documents a stream address. The browser uses that address directly, without embedding the player or its tracking calls. OpenBTS addresses cellular infrastructure and is outside this playback path.

## Reuse now

| Reference | Decision |
| --- | --- |
| [fm1-audio-router](https://github.com/maxravedj/fm1-audio-router/tree/db71f370aa3b327e298b818855ba952dd3b9948f) | Pin the tested tree with its modified platform and codecs. Enter a selected page through a one-shot restart. Keep its USB and radio paths together. |
| [fm1-base](https://github.com/charlesvestal/fm1-base/tree/290bd39f75600e425d662f7c448562bc080bf5a1) | Use the matching platform inside Audio Router. Evaluate the separate host simulator for network tests. Mixing revisions risks mismatched storage and USB interfaces. |
| [fm1-radio](https://github.com/charlesvestal/fm1-radio/tree/494c2a655f4cf3bd5130886133b6ab67103c6bf9) | Adapt the network browser and keyboard. Its complete application already needs about 576 KB plus a places cache. Defer Radio Garden until storage, TLS validation and stream decoding have budgets. |
| [optimist](https://github.com/charlesvestal/optimist) | Use Henri David's radio stack via the pinned platform. Keep the station and Bluetooth receiver in separate modes. |
| [fm1-reader](https://github.com/charlesvestal/fm1-reader/tree/82740319ad4b0e48856e15b5f5ef65d0d555834d) | Use protocol v1 in the additional runtimes. Limit Wi-Fi announcements to labels and status. Next, prototype instrument support with HELLO, WHERE, SAY, BYE, idle timeout and rate limiting. |

## Instrument ideas after device approval

| Project | Smallest useful experiment |
| --- | --- |
| [fm1-loom](https://github.com/charlesvestal/fm1-loom) | First choice. Borrow a rhythm while retaining another melody. Preview, cancel, apply and undo within the existing 64-record pool. |
| [fm1-x0x](https://github.com/charlesvestal/fm1-x0x) | Record selected knob motion into step locks. Report a full pool before writing. |
| [fm1-chordism](https://github.com/charlesvestal/fm1-chordism) | Test a chord scene with a small interval table and voice-leading rules. |
| [fm1-fomni](https://github.com/charlesvestal/fm1-fomni) | Try a white-key strum gesture in ARP without changing the direct keyboard. |
| [fm1-polly](https://github.com/charlesvestal/fm1-polly) | Sequence scene changes and chord cues at bar boundaries before adding an arranger. |
| [fm1-amb](https://github.com/charlesvestal/fm1-amb) | Try unequal loop lengths and Euclidean accents as reversible generator options. |
| [fm1-monk](https://github.com/charlesvestal/fm1-monk) | Prototype formants on one voice and measure headroom at 60 MHz. |
| [fm1-ctl](https://github.com/charlesvestal/fm1-ctl) | Consider banks of controller mappings. Check channel routing and feedback first. |
| [fm1-velocity](https://github.com/charlesvestal/fm1-velocity) | Characterize the supported key rows and ADC calibration on hardware before promising pressure or velocity across the keyboard. |
| [fm1-boardwalk](https://github.com/charlesvestal/fm1-boardwalk) | Reuse the guided ear-training idea in a tutorial outside the performance loop. |
| [fm1-ocarina](https://github.com/charlesvestal/fm1-ocarina) | Try LED phrase guidance with explicit opt-in and restoration of normal stage LEDs. |
| [fm1-mocky](https://github.com/charlesvestal/fm1-mocky) | Study screen previews over SysEx for the editor, with private fields excluded. |
| [fm1-ripple](https://github.com/charlesvestal/fm1-ripple) | Defer plugins and USB drive storage until execution limits and flash ownership are defined. |

## Tools and storage boundaries

| Reference | Decision |
| --- | --- |
| [m-apps fork](https://github.com/charlesvestal/m-apps/tree/e02a7a8c6d7670d9c4391878eb544218faf0aa12) and [original](https://github.com/jvitkauskas/m-apps/tree/aaa11fda4943d6578fa642f27bb64a3cce76073c) | The fork adds file tests and sharing and changes slot and MP3 tools. Keep standalone Rust diagnostics in RAM. Avoid slot writing and network file shares in the stage firmware. |
| [m-bootloader](https://github.com/charlesvestal/m-bootloader) | Preserve the installed bootloader. The eight menu rows do not install eight firmware packages. |
| [FM-1-transporter](https://github.com/charlesvestal/FM-1-transporter) | Keep physical recovery and transfer tooling outside MDMA. |
| [melodee](https://github.com/charlesvestal/melodee) | Study recovery, packing and backup. The pinned platform already credits the original compressed loader work. |
| [fm1-dock](https://github.com/joakimeriksson/fm1-dock/blob/2358f4f54eb515f7dc9096b0ee8c732c1b96ac8e/firmware/src/dock.c#L160-L168) | Adopt range, length and checksum checks. Its module area `0x96000–0xDFFFF` intersects the MDMA main save and advanced settings. Its `0xEA000–0xFBFFF` banks overlap all four backup pairs. Do not transplant its flash map. |
| [fm1_open](https://github.com/m-vave/fm1_open/tree/1c93fc6b3cf8a121b0cd1f96c117583972779087) | Review the V14 MIDI router, eight-track sample workflow and transfer protocol for future trimming and assignment. Check SDK terms and the application exception before sharing code. |
| [fm1-sampler](https://github.com/ferluht/fm1-sampler/blob/e4aa8fa01d905050db07289c4aca394c70c2eaa0/PROTOCOL.md) | The phone runs the sampler and looper and sends stereo USB audio back. Its relative CC16–22 values and DAW SysEx need a separate profile. The existing controller sends absolute values. |
| [fm1-custom-fw](https://github.com/aroum/fm1-custom-fw/tree/8e6529a3b97c434c6acfa1f6ea06d40e3c10eaa2) | Screened 322 numbered entries and checked the flash warning. Both source paths recognize Puya `0x856014` and UCUN `0xB36014`. A recognized ID still needs a real write, power cycle and recovery test. |

Further references from the catalog include [Witchbox](https://github.com/davidpryan/witchbox) for two-step rhythm, [Finton](https://github.com/justynroberts/fm1-finton) for trance progressions, [Break Choppah](https://github.com/profikid/fm1-break-choppah) for slicing and [Trawler](https://github.com/y6zkcqnf5r-hue/fm1-trawler) for tracker tables. Keep those experiments outside this candidate. No public forks or replacement bootloaders are required.
