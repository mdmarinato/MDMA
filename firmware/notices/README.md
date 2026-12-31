# Source and notices for the MDMA firmware

MDMA and the combined work are distributed under [GPL version 3](../../LICENSE). Keep this directory and the sources with the firmware. Upstream files retain their licenses. No certification, affiliation or endorsement is claimed.

**Open distribution review.** The [AC79 input inventory](ac79-distribution.md) covers the three SDK files embedded in FM-1 packages and the additional compiler runtime in native radio diagnostics. Verify each component’s redistribution terms, source and notices before a new release.

- The instrument, update loader and platform use [Dinghy ea1b6bf](https://github.com/zvenson/dinghy/tree/ea1b6bf5973b11f9b4b806d08155602aaa0b505e). See its [contributors and notices](https://github.com/zvenson/dinghy/blob/ea1b6bf5973b11f9b4b806d08155602aaa0b505e/LICENSING.md).
- The [ST7789V initialization patch](../patches/lcd-st7789v.patch) comes from [Dinghy 0.6.1](https://github.com/zvenson/dinghy/commit/db6625d25f5f94ae244c4f013251126c68649007) under GPL-3.0-only. Jake Handy identified the M-VAVE display sequence for h1.
- The opt-in Radio page uses the TCP and IPv4 core of [lwIP 2.2.1](https://github.com/lwip-tcpip/lwip/tree/77dcd25a72509eb83f72b033d219b1d40cd8eb95) under its [BSD license](lwip.txt). The [station hook](../patches/hub.patch) passes local port 80 packets to that stack. The [browser page](../hub/index.html) is original MDMA code. Station audio and directory data remain with their providers. See the [station and accessibility credits](../../docs/licenses.md#credits-through-099-beta).
- The unified build links the Bluetooth and Wi-Fi drivers into the instrument. The [SBC decoder](https://github.com/maxravedj/fm1-audio-router/tree/db71f370aa3b327e298b818855ba952dd3b9948f/src/bt/br/sbc_dec) is copyright 2014 The Android Open Source Project and 2002–2006 Open Interface North America, Inc., licensed under [Apache 2.0](Apache-2.0.txt). The [build script](../build.py) pins the upstream revision. See [build instructions](../../docs/build.md) for staging.
- Both the unified radio drivers and the archived RC1 runtimes use [Audio Router db71f37](https://github.com/maxravedj/fm1-audio-router/tree/db71f370aa3b327e298b818855ba952dd3b9948f), including its specific fm1-base revision. Read the [source inventory](https://github.com/maxravedj/fm1-audio-router/blob/db71f370aa3b327e298b818855ba952dd3b9948f/LICENSING.md) and [credits](https://github.com/maxravedj/fm1-audio-router/blob/db71f370aa3b327e298b818855ba952dd3b9948f/CREDITS.md). These include the router by maxravedj, Charles Vestal's fm1-base, Leo Kuroshita and Hügelton Instruments' [Felucca BSP](Felucca-BSP.txt), Henri David's Optimist radio stacks and the compressed loader work by Kerem Kilic and Charles Vestal. The Wi-Fi network selector and keyboard adapt [Charles Vestal's FM-1 Radio](https://github.com/charlesvestal/fm1-radio/blob/494c2a655f4cf3bd5130886133b6ab67103c6bf9/app/app.c).
- The [MPL 2.0](MPL-2.0.txt) applies to the corresponding platform files, their [changes](../patches/advanced.patch) and the marked [native listener](../src/mdma_network_listen.h) and [RC1 Wi-Fi sources](../advanced/wifi/app.c). Other components carry [Apache 2.0](Apache-2.0.txt), [micro-ecc BSD terms](BSD-2-Clause-micro-ecc.txt), [AAC notices](AAC.txt) and the [Sony LDAC certification notice](LDAC.txt). Fonts include [Barlow](Barlow-OFL.txt) and [Terminus](Terminus-LICENSE.txt).
- For the archived RC1 router, the [libfreeaptx decoder sources](https://github.com/maxravedj/fm1-audio-router/tree/db71f370aa3b327e298b818855ba952dd3b9948f/src/bt/br/aptx_dec) are available under [LGPL 2.1](LGPL-2.1.txt) or later. To modify and relink, check out this MDMA revision, include your changes to those sources in the router patch and follow the [build instructions](../../docs/build.md). Use the build command for modified sources. Verification against the unchanged digest only applies to unmodified builds.

For RC1, the [build script](https://github.com/mdmarinato/MDMA/blob/f4600c1ff6d4d15b9d20ac9c9f1c2f13e5738cf8/firmware/build.py), [Dinghy preparation](https://github.com/mdmarinato/MDMA/blob/f4600c1ff6d4d15b9d20ac9c9f1c2f13e5738cf8/firmware/prepare-dinghy.sh) and [runtime preparation](../advanced/prepare.py) fetch the pinned source trees, apply the included patches and reproduce the image. Only the code and initialized data of each additional runtime are included. No separate router bootloader is installed.

## Native-radio laboratory additions (not release components)

The opt-in native-radio lab is independent of the existing browser Radio
page and is not currently a firmware package for distribution. See the
[consolidation audit](../../labs/native-radio/CONSOLIDATION.md) for the
qualification boundary.

- The native code vendors [minimp3](https://github.com/lieff/minimp3) under
  the CC0 dedication retained at the top of
  [the header](../../labs/native-radio/minimp3.h). The initial imported
  header is byte-identical to Radio To Drone revision
  `0ca2e2940367f48da7b6c6f27624a6ce93b93c9d`, path
  `app/third_party/minimp3.h` (SHA-256
  `57e437c5c1f0e8b243885d3929c8973b5e6c778451e0100ab4251d19915cb3ad`).
  The modified header retains the dedication and attribution; MDMA adds
  optional bounded exact-frame/synthesis switches. No RTD application
  TLS policy or station material is included in that decoder import.
- The native TLS lab compiles [BearSSL 0.6](https://www.bearssl.org/)
  from the independently pinned source
  `8ef7680081c61b486622f2d983c0d3d21e83caad`, not vendored firmware
  binaries. [BearSSL's MIT notice](BearSSL-MIT.txt) is copied from that
  source (trailing whitespace normalized only). The upstream notice and
  pinned source/build recipe belong with any future distributed image
  containing the library.
- Native raw TCP and Wi-Fi framing continue to use the same pinned lwIP
  BSD and Audio Router/MPL platform sources described above. The lab
  changes do not change their upstream license identifiers.
- Optional `test_mad.sh` benchmarks independent libmad GPL-2.0-or-later
  source `d6df2dd57747661e3562e22fd16dc410bec4ab0a`; it does not link
  libmad into the native target. Host-only TLS peer fixtures also use
  tlslite-ng `7e95ea1a86c0d42d8d931ff14134d31f01ce1d76` (mixed
  public-domain/BSD/LGPL-2 terms per its LICENSE), Python ecdsa 0.19.1,
  six 1.17.0, OpenSSL and FFmpeg as test inputs/tools, not device runtime
  dependencies.
- **Open distribution blocker:** the target linker probe links actual
  compiler floating-point/runtime helpers from the pinned toolchain
  `pi32v2/lib/libcompiler-rt.a` (observed archive SHA-256
  `3ef2e8562ff5fca3307ea4fc5fb7f408003eb288954004e55305c9d8a2dd15d1`).
  Its exact corresponding source/revision, license/notice and any
  redistribution or relinking requirements have not been established in
  this audit; its name alone does not prove generic LLVM licensing.
  Do not distribute a native diagnostic image until those items and
  the complete target dependency notices/source recipe are resolved.

Decoder and TLS software terms do not grant rights in station audio.
All native fixtures here generate synthetic tones, ephemeral local roots,
and reference PCM in temporary directories; there is no new public
station recording, protected score, key or release package in the branch.
