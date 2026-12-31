# FM-1 distribution review for pinned AC79 inputs

**Stock 1.3.0 decision.** The [release notices](../../tools/stock-1.3.0/NOTICES.md) document the three named inputs and their inclusion in the [corresponding source kit](../../downloads/v1.3.0/README.md). The native-radio compiler runtime is a separate open review. Keep diagnostic firmware local.

## SDK files inside the package

[MDMA's build](../build.py) pins JieLi's
[AC79 SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK/tree/d179b4484759423312073f5fbb232501aa491047/cpu/wl82/tools)
at `d179b4484759423312073f5fbb232501aa491047`. Paths below are relative
to `cpu/wl82/tools/`. The pinned
[Dinghy packer](https://github.com/zvenson/dinghy/blob/ea1b6bf5973b11f9b4b806d08155602aaa0b505e/tools/fm1pkg_make.py#L132-L178)
places the boot payload in the flash image header area, the configuration
file after the application slot and the EQ table in the nested configuration
directory. All three contribute bytes to the update package.

| Input | Bytes | SHA-256 before packaging |
| --- | ---: | --- |
| `uboot.boot` | 14,536 | `4e3b4c220dc96641cb5a723f41e68ce41d5261ae9434bb33fbd7f2c59976ded4` |
| `cfg_tool.bin` | 383 | `276579954f076886a6a7694f65dc71c034a63a2c204b76749065c0ac7b010d1b` |
| `cfg/eq_cfg_hw.bin` | 655 | `41167491bffed4651750719c973d2758adeb9021a5670d02d6a53c85ed80ea7d` |

The local inputs matched the Git blob IDs in the
[SDK tree](https://gitee.com/api/v5/repos/Jieli-Tech/fw-AC79_AIoT_SDK/git/trees/d179b4484759423312073f5fbb232501aa491047?recursive=1)
and the three SHA-256 values in `evidence.json` under
`provenance.sdk.files_sha256` for stock firmware
`fe5bd26058ab56d20993802d49152d4d7a090124a910f16f6cda59e982649b0d`.
That local build recorded `source_dirty: true` at `cd17a102`. It provides
input and package identity only. Repeat the check on every clean release
build.

The [SDK root license](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK/blob/d179b4484759423312073f5fbb232501aa491047/LICENSE)
matches [our copy of Apache 2.0](Apache-2.0.txt) byte for byte
(SHA-256 `c71d239df91726fc519c6eb72d318ec65820627232b2f796219e87dcf35d0ab4`).
[Dinghy's inventory](https://github.com/zvenson/dinghy/blob/ea1b6bf5973b11f9b4b806d08155602aaa0b505e/LICENSING.md#L23)
lists the three files under Apache 2.0. The complete pinned tree contains
no root `NOTICE` or separate license or notice file under `cpu/wl82/tools/`.
The [Audio Router inventory](https://github.com/maxravedj/fm1-audio-router/blob/db71f370aa3b327e298b818855ba952dd3b9948f/LICENSING.md#L113) names the same three files under Apache 2.0. Based on the pinned tree, the root terms and the two explicit file lists, this release treats these inputs as Apache 2.0 materials. This assessment does not assert separate confirmation by the vendor.

The stock kit retains the SDK files unedited with the original license. Apache 2.0 sections 2 and 4 cover distribution in object form subject to the license conditions. The first-stage vendor boot program and the two configuration entries are independent inputs to the packer. They are kept separate from the linked GPL work. The kit includes the exact bytes needed to package the application, together with the editable GPL application, loader, patches, generators and installation tools. The following details record the limits of vendor source availability.

- **Boot payload.** The [SDK packaging script](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK/blob/d179b4484759423312073f5fbb232501aa491047/cpu/wl82/tools/download.c)
  takes an existing `uboot.boot`. No corresponding source and build recipe
  for these exact bytes was established. The similarly named copy under
  `loader_tools/` has a different Git blob ID.
- **Configuration.** The [AC791N configuration project](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK/tree/d179b4484759423312073f5fbb232501aa491047/cpu/wl82/tools/AC791N_config_tool)
  references `luaconfig` and `sdk.jcf`. The latter is a ZIP archive
  (SHA-256 `3fb1ae5853550a34a3c6ef5695324777ee5d8fabe2a5ff240a3e49be6ff2cce9`).
  Its `src/fw_create.lua` names `cfg_tool.bin` as an output. The exact
  generator version and saved settings that reproduce the 383 bytes remain
  unverified. The [application code](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK/blob/d179b4484759423312073f5fbb232501aa491047/apps/common/config/new_cfg_tool.c)
  opens the file.
- **EQ table.** The SDK tree assigns `cfg/eq_cfg_hw.bin` and
  `AC791N_config_tool/eq_cfg_hw_mode0.bin` the same Git blob ID,
  `3917b5662ef800a4087d91e82873f2610479cd26`. Mode 1 and the
  `loader_tools/` copy differ. The editable representation and generation
  procedure for mode 0 remain unverified.

## Stock 1.3.0 verification

The clean [tagged build](https://github.com/mdmarinato/MDMA/tree/1a60352fe5e93a1977623982e2b1263796ff4a1c) used `--stage-release 1.3.0` against the earlier active manifest. A second clean build at `7567043b22bceca404beae5c3113f503fd864a3b` used the updated manifest. Both produced the same 612,252-byte [stock file digest](../release.sha256). The three SDK input hashes in the clean tagged evidence match the table above. The stock map contains no `libcompiler-rt.a` entries.

The 18 changed bytes relative to 1.2.9 cover the version and checksums. The three SDK payloads remain in the complete image. The public incremental tools contain no copy of those payloads. The complete stock file and matching notices are now distributed alongside the optional tools.

## Additional native radio runtime

The [mirrored toolchain release](https://github.com/DimmKirr/setup-fm1-toolchain/releases/tag/toolchain-20260730.1)
lists separate digests for the original download and the mirrored archive.
The [mirror workflow](https://github.com/DimmKirr/setup-fm1-toolchain/blob/e75c242c6a7ecfba6761f2c29920ff879cb9a3c0/.github/workflows/vendor-sync.yml#L192-L208)
extracts, renames and repacks the toolchain. We verified the archive
used by MDMA. The upstream download digest remains independently
unconfirmed. The locally checked `toolchain-20260730.1.tar.xz`
matched SHA-256 `d3fc3be92cfc07ccb0ac682b3b2e41e4d14593426067e6c3c6e908db2f90c0e0`.
Inside it, `toolchain/pi32v2/lib/libcompiler-rt.a` has 96,710 bytes,
158 archive members and SHA-256
`3ef2e8562ff5fca3307ea4fc5fb7f408003eb288954004e55305c9d8a2dd15d1`.
Other toolchain variants have archives with the same basename. The
[native probe](../../labs/native-radio/test_link_budget.sh) selects this
specific path. The reviewed stock application map contained no reference
to this archive.

In the [isolated native profile](../../labs/native-radio/PROFILE_MATRIX.md)
at `bf26c55df69c37dddc5379fb077f4788e91c02eb`, both the narrow and
broad TLS maps included nonempty linked sections from these seven
members. This check used the packed baseline without USB visuals.
Each hash covers the original archive member before linking.

| Archive member | Bytes | SHA-256 |
| --- | ---: | --- |
| `addsf3.o` | 664 | `55ce0165bcba1a06b2a9c62ddd8e9e4d6d6a76e11bc7f21e8d9eb1b251c6930d` |
| `comparesf2.o` | 616 | `a747a3dbb9abde85471f7e7f146c4ee7bc8c52450f6b0fc74da6eaaba58dce77` |
| `divsf3.o` | 632 | `3e513567d0f6b63c8a7a8b6b919b2a5a8d2cf9b9e46b0dd18be38ace8584eebd` |
| `fixsfsi.o` | 380 | `3d68b180d37ceb32f718acdc3d9626774b72af1903a4af4551a999acb7ee2437` |
| `floatsisf.o` | 400 | `82d49191706d5c760d63161705395d86ae6bc3bda97ad26c2794abd9ccaf091c` |
| `mulsf3.o` | 608 | `57bf3c8dc2d08eda01fbfa12c8a6f633bdf631ce65b783f266700310f6b2d25d` |
| `subsf3.o` | 392 | `9a038033e8303b3955a6701525f06597c110b5b2ee3fe4b24da81d7f4809594d` |

The bundled `toolchain/README.md` describes tool selection and linker file
limits. No runtime-specific grant, corresponding source revision, vendor
patches or rebuild recipe was identified in the tar listing and README.
The [installer's MIT statement](https://github.com/DimmKirr/setup-fm1-toolchain/blob/e75c242c6a7ecfba6761f2c29920ff879cb9a3c0/README.md#license)
and a familiar archive name cannot establish the runtime's terms.

## Evidence needed before distribution

For the experimental native-radio runtime, changed inputs or other profiles, use the following checks.

1. Establish permission to convey each exact payload in the intended
   package. Record rightsholders, applicable terms, exceptions, changes
   and required notices. If Apache 2.0 applies, review section 4 for
   license copies, notices and modification markings.
2. Assess each component's relationship to the [GPLv3](../../LICENSE)
   work under sections 1, 5 and 6. Document the basis for any exclusion.
   For covered components, collect the preferred form for modification,
   build and installation scripts and any required Installation Information.
   Review any additional runtime relinking obligations.
3. Preserve a clean, per-profile input record, final link map, package
   digest and matching source and notice set. Recheck any changed member,
   variant or payload before publishing.
