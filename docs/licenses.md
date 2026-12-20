# MDMA source and licenses

MDMA is independent performance firmware for the M-VAVE FM-1. It is distributed under the [GNU General Public License, version 3 only](../LICENSE). The source, build instructions and control guide for each public firmware are linked below.

| Release | Source | Build | Controls |
| --- | --- | --- | --- |
| [0.8.5](../downloads/v0.8.5/README.md) | [v0.8.5](https://github.com/mdmarinato/MDMA/tree/v0.8.5) | [Build 0.8.5](https://github.com/mdmarinato/MDMA/blob/v0.8.5/docs/build.md) | [Play 0.8.5](https://github.com/mdmarinato/MDMA/blob/v0.8.5/docs/controls.md) |
| [0.5.7](../downloads/v0.5.7/README.md) | [v0.5.7](https://github.com/mdmarinato/MDMA/tree/v0.5.7) | [Build 0.5.7](https://github.com/mdmarinato/MDMA/blob/v0.5.7/docs/build.md) | [Play 0.5.7](https://github.com/mdmarinato/MDMA/blob/v0.5.7/docs/controls.md) |

Both releases use [Dinghy ea1b6bf](https://github.com/zvenson/dinghy/tree/ea1b6bf5973b11f9b4b806d08155602aaa0b505e). Keep the [platform credits and licensing inventory](https://github.com/zvenson/dinghy/blob/ea1b6bf5973b11f9b4b806d08155602aaa0b505e/LICENSING.md) with the source. They cover zvenson's Dinghy work, Felucca by Leo Kuroshita and Hügelton Instruments, SLOOP and other contributors.

- The Terminus 8 × 16 font by Dimitar Toshkov Zhekov is covered by the [SIL Open Font License 1.1](../firmware/notices/Terminus-LICENSE.txt).
- The AC79 SDK packaging files from Zhuhai Jieli Technology Co., Ltd. are covered by the [Apache License 2.0](../firmware/notices/Apache-2.0.txt). The build instructions identify the compiler and SDK revision.
- The Dinghy designburg signet is reserved to its owner. Project and device names belong to their respective owners. MDMA does not imply endorsement by M-VAVE or any upstream project.

Use the tagged source when reproducing a public package. The unified development source links components from the [pinned radio platform](../firmware/notices/README.md) into the instrument. The [0.8.6-rc1 test firmware](../downloads/v0.8.6-rc1/README.md) adds the router, network stack and decoders. It has [additional licenses and notices](../firmware/notices/README.md).
