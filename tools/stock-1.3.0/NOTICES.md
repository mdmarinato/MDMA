# MDMA 1.3.0 for the M-VAVE FM-1 · distribution notices

These notices apply to the stock `mdma-1.3.0.fwsc`, 612,252 bytes, SHA-256 `a404cb7c10bce4fee64705c964ec359c70f1f539e923322436f546022974c141`. Retain the notices, license texts and matching sources when redistributing. No warranty is provided. Product names identify compatibility. Their owners do not endorse this project.

[Release and checksums](https://github.com/mdmarinato/MDMA/releases/tag/v1.3.0) · [Tagged MDMA source](https://github.com/mdmarinato/MDMA/tree/1a60352fe5e93a1977623982e2b1263796ff4a1c) · [Installation and recovery](https://github.com/mdmarinato/MDMA/blob/main/docs/install.md)

## Application, update loader and corresponding source

MDMA by mdmarinato builds on Dinghy by zvenson and contributors. The combined application and update loader are released under the GNU General Public License version 3 only. See `LICENSE.txt` on the release and `mdma/LICENSE` in `MDMA-1.3.0-source.zip`. The same release offers the source archive alongside the binary under GPLv3 section 6(d). It includes the programs, input definitions, source patches, generators, build and installation tools, upstream notices and a local build helper. The original tag preserves its earlier 1.2.9 release manifest. Use the 1.3.0 staging recipe below.

- [Dinghy ea1b6bf](https://github.com/zvenson/dinghy/blob/ea1b6bf5973b11f9b4b806d08155602aaa0b505e/LICENSING.md) includes work by Leo Kuroshita and Hügelton Instruments (Felucca), isod89 (SLOOP), M. Geisler, ChanceTheMaker and zvenson. See `dinghy/LICENSING.md` and original file headers. The display initialization follows Dinghy 0.6.1 and Jake Handy’s panel work. The designburg signet is excluded. MDMA uses its own splash.
- [FM-1 Audio Router db71f37](https://github.com/maxravedj/fm1-audio-router/blob/db71f370aa3b327e298b818855ba952dd3b9948f/LICENSING.md) by maxravedj includes Charles Vestal’s fm1-base, Optimist work by Henri David, platform work by Leo Kuroshita and contributions by Kerem Kilic. See `router/LICENSING.md`, `router/CREDITS.md`, `router/src/bsp/NOTICE` and file-level MPL 2.0 terms. The stock application uses selected driver and codec sources. The kit includes the editable upstream files and MDMA’s patches and generators. The original inventories also list components outside this build.
- The SBC decoder includes Copyright 2014 The Android Open Source Project and Copyright 2002–2006 Open Interface North America under Apache 2.0. The kit retains the upstream comments, notices and change markings. See `router/src/LICENSES`, `router/src/bt/br` and `mdma/firmware/notices` for the Apache, BSD, MPL, codec and font notices, including Terminus and Barlow.
- [lwIP 2.2.1](https://github.com/lwip-tcpip/lwip/tree/77dcd25a72509eb83f72b033d219b1d40cd8eb95) is distributed with its BSD notice in `lwip/COPYING` and `mdma/firmware/notices/lwip.txt`. Preserve those terms and the micro-ecc BSD notice in `mdma/firmware/notices/BSD-2-Clause-micro-ecc.txt`.

MDMA changes the application, platform integration, memory layout, display, USB and MIDI handling, local network and storage integration. See `mdma/firmware/patches`, `mdma/firmware/prepare-dinghy.sh`, `mdma/firmware/tools` and `mdma/firmware/hub`. The build applies changes to temporary copies. Original authorship and third-party license texts remain in the source kit.

## JieLi AC79 SDK · three separate inputs

JIELI (Zhuhai Jieli Technology Co., Ltd.), [AC79 AIoT SDK d179b448](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK/tree/d179b4484759423312073f5fbb232501aa491047/cpu/wl82/tools). For this release the three files below are treated as Apache License 2.0 materials. The basis is the [SDK root license](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK/blob/d179b4484759423312073f5fbb232501aa491047/LICENSE), the [specific Dinghy inventory](https://github.com/zvenson/dinghy/blob/ea1b6bf5973b11f9b4b806d08155602aaa0b505e/LICENSING.md#L23) and the [specific Audio Router inventory](https://github.com/maxravedj/fm1-audio-router/blob/db71f370aa3b327e298b818855ba952dd3b9948f/LICENSING.md#L113). Both inventories identify all three by name. The pinned SDK tree had no separate license or NOTICE in the tools subtree and no root NOTICE. This is a documented scope assessment. No separate vendor confirmation is claimed.

| Original input under `cpu/wl82/tools/` | Bytes | SHA-256 |
| --- | ---: | --- |
| `uboot.boot` | 14,536 | `4e3b4c220dc96641cb5a723f41e68ce41d5261ae9434bb33fbd7f2c59976ded4` |
| `cfg_tool.bin` | 383 | `276579954f076886a6a7694f65dc71c034a63a2c204b76749065c0ac7b010d1b` |
| `cfg/eq_cfg_hw.bin` | 655 | `41167491bffed4651750719c973d2758adeb9021a5670d02d6a53c85ed80ea7d` |

The [packer](https://github.com/zvenson/dinghy/blob/ea1b6bf5973b11f9b4b806d08155602aaa0b505e/tools/fm1pkg_make.py#L132-L178) places the existing SDK first-stage boot program in its own boot region and the configuration and EQ data in separate entries. They are independent packaging inputs, outside the linked MDMA application and Dinghy update loader. Their byte-for-byte SDK copies are supplied under `ac79/` with `ac79/LICENSE`. The packaged image adds the normal container structure and encoding. No SDK input was edited. Apache 2.0 sections 2 and 4 allow object distribution subject to the license conditions. The full license is attached as `Apache-2.0.txt`. The kit records the original Git object identifiers in `ac79-inputs.json`.

The SDK supplies these inputs in prebuilt form. The kit makes no claim to reproduce the first-stage boot program from vendor source or to include the vendor’s original configuration project settings. They are used as supplied when rebuilding the GPL work. No license conclusion is extended to the full SDK, the separate compiler distribution or experimental profiles. The stock application link map contains no `libcompiler-rt.a` entries.

## Rebuild and install

On Linux x86-64 install Python 3.10 or later, Pillow, Node.js, Git, curl, tar and xz. Extract `MDMA-1.3.0-source.zip`, change to `MDMA-1.3.0-source` and use a new destination file.

```sh
sha256sum --strict -c SHA256SUMS
python3 rebuild.py ../mdma-1.3.0.fwsc
sha256sum ../mdma-1.3.0.fwsc
```

The helper stages the bundled trees in a temporary directory. It substitutes local copies for the three Git downloads and sets `AC79_SDK` to the included input directory. The tagged command is `python3 firmware/build.py build --stage-release 1.3.0` from `mdma/`. The default compiler download is [toolchain-20260730.1](https://github.com/DimmKirr/setup-fm1-toolchain/releases/tag/toolchain-20260730.1), SHA-256 `d3fc3be92cfc07ccb0ac682b3b2e41e4d14593426067e6c3c6e908db2f90c0e0`. The compiler is a separate build tool. Set `JIELI_TOOLCHAIN` to the absolute toolchain directory to use an existing installation. To build your changes, edit the source trees and run `python3 rebuild.py --modified ../local-build.fwsc`. Only unmodified output is expected to match the stock digest.

Back up cities and captures before installation. Select the verified .fwsc file in the FM-1 Firmware Hub with a USB data cable. Confirm the FM-1 and `FM-1_63770001` before proceeding. The kit includes `dinghy/tools/fm1_install.py` and the packaging scripts. Keep the previously verified firmware for recovery. No physical test is claimed.
