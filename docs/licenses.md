# MDMA source and licenses

**MDMA 1.3.0** · [Corresponding source](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/MDMA-1.3.0-source.zip) · [Notices](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/MDMA-1.3.0-NOTICES.md) · [GPLv3](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/LICENSE.txt) · [Apache 2.0](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/Apache-2.0.txt) · [Input review](../firmware/notices/ac79-distribution.md)

[0.9.9 Beta source](https://github.com/mdmarinato/MDMA/tree/v0.9.9) · [0.9.6 test source](https://github.com/mdmarinato/MDMA/tree/62b3aec1608df891f9dd2e9c142e5fec4f1f2284) · [0.9.5 checkpoint](../downloads/v0.9.5/README.md) · [Stable 0.8.5](../downloads/v0.8.5/README.md)

The new vocal synth and moving logo use local code and the project's splash artwork. The display protocols interoperate with [FM1Mirror](https://github.com/davidpryan/FM1Mirror), [Big Screen for Android](https://github.com/pfkellogg/fm1-big-screen-android) and the [fm1-base mirror](https://github.com/charlesvestal/fm1-base/blob/290bd39f75600e425d662f7c448562bc080bf5a1/device/mirror.c). Those client applications are separate downloads.

MDMA is independent performance firmware for the M-VAVE FM-1. It is distributed under the [GNU General Public License, version 3 only](../LICENSE). The source, build instructions and control guide for each public firmware are linked below.

| Release | Source | Build | Controls |
| --- | --- | --- | --- |
| [0.9.2](../downloads/v0.9.2/README.md) | [v0.9.2](https://github.com/mdmarinato/MDMA/tree/a0210ac75ff0ceee465d1f88dc82ed5ac37030d3) | [Build 0.9.2](https://github.com/mdmarinato/MDMA/blob/a0210ac75ff0ceee465d1f88dc82ed5ac37030d3/docs/build.md) | [Play 0.9.2](https://github.com/mdmarinato/MDMA/blob/a0210ac75ff0ceee465d1f88dc82ed5ac37030d3/docs/controls.md) |
| [0.8.5](../downloads/v0.8.5/README.md) | [v0.8.5](https://github.com/mdmarinato/MDMA/tree/v0.8.5) | [Build 0.8.5](https://github.com/mdmarinato/MDMA/blob/v0.8.5/docs/build.md) | [Play 0.8.5](https://github.com/mdmarinato/MDMA/blob/v0.8.5/docs/controls.md) |
| [0.5.7](../downloads/v0.5.7/README.md) | [v0.5.7](https://github.com/mdmarinato/MDMA/tree/v0.5.7) | [Build 0.5.7](https://github.com/mdmarinato/MDMA/blob/v0.5.7/docs/build.md) | [Play 0.5.7](https://github.com/mdmarinato/MDMA/blob/v0.5.7/docs/controls.md) |

These releases use [Dinghy ea1b6bf](https://github.com/zvenson/dinghy/tree/ea1b6bf5973b11f9b4b806d08155602aaa0b505e). Keep the [platform credits and licensing inventory](https://github.com/zvenson/dinghy/blob/ea1b6bf5973b11f9b4b806d08155602aaa0b505e/LICENSING.md) with the source. They cover zvenson's Dinghy work, Felucca by Leo Kuroshita and Hügelton Instruments, SLOOP and other contributors.

- The Terminus 8 × 16 font by Dimitar Toshkov Zhekov is covered by the [SIL Open Font License 1.1](../firmware/notices/Terminus-LICENSE.txt).
- The pinned JieLi AC79 SDK includes an [Apache 2.0 license](../firmware/notices/Apache-2.0.txt). The [distribution review](../firmware/notices/ac79-distribution.md) documents the three named SDK inputs, their hashes, the basis for Apache 2.0 distribution and the distinction between the vendor boot program and the GPL update loader.
- The Dinghy designburg signet is reserved to its owner. Project and device names belong to their respective owners. MDMA does not imply endorsement by M-VAVE or any upstream project.

The unpublished native-radio laboratory has additional [dependency notices and a distribution blocker](../firmware/notices/README.md#native-radio-laboratory-additions-not-release-components) and a [qualification audit](../labs/native-radio/CONSOLIDATION.md). Do not distribute its diagnostic links as public firmware.

Use the tagged source when reproducing a public package. Version 0.9.2 links components from the [pinned radio platform](../firmware/notices/README.md) into the instrument. The [0.8.6-rc1 test firmware](../downloads/v0.8.6-rc1/README.md) adds the router, network stack and decoders. It has [additional licenses and notices](../firmware/notices/README.md).

## Credits through 0.9.9 Beta

- **Instrument and editor** — [mdmarinato](https://github.com/mdmarinato), built on [Dinghy](https://github.com/zvenson/dinghy). The updated display initialization follows Dinghy 0.6.1 and Jake Handy’s work on the panel sequence.
- **Audio and connectivity** — [maxravedj’s Audio Router](https://github.com/maxravedj/fm1-audio-router), Charles Vestal’s fm1-base and [FM-1 Radio](https://github.com/charlesvestal/fm1-radio), Henri David’s Optimist radio stacks and the lwIP contributors. See [component revisions and licenses](../firmware/notices/README.md) for the SBC decoder, platform and loader credits.
- **Accessibility and testing** — Charles Vestal’s [FM-1 Reader](https://github.com/charlesvestal/fm1-reader), [Big Screen](https://github.com/pfkellogg/fm1-big-screen) by pfkellogg and [FM-1 Emu](https://github.com/joakimeriksson/fm1-emu) by Joakim Eriksson. These are separate companion projects.
- **Station discovery** — [Radio Browser](https://www.radio-browser.info/) supplies directory results. [Nightride FM](https://nightride.fm/) supplies Nightride, Chillsynth and Datawave. [Radio France](https://www.radiofrance.com/) supplies FIP, FIP Electro, FIP Jazz and FIP Groove. [RMF FM](https://www.rmf.fm/) supplies RMF FM. Station content and availability remain with the providers.
