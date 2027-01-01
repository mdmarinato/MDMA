# Build and test MDMA

Run commands from the repository root. The [1.3.0 output manifest](../firmware/release.sha256) identifies the official build. Historical manifests in [firmware/history](../firmware/history/) are excluded from selection. For development builds, the first existing manifest wins in this order — development, preview, candidate, release. Run `make verify` on Linux to check the repository, reproduce the image and run the host suite.

## Unified instrument

Use `make quick` during development. With the verified package in `build/`, set EMU_DIR as described below, run `make bench` and save the output of `make report`. Check [Advanced](advanced.md) in all three skins and repeat the [physical tests](hardware.md) on the exact image.

The build fetches [Audio Router db71f37](https://github.com/maxravedj/fm1-audio-router/tree/db71f370aa3b327e298b818855ba952dd3b9948f) to compile radio support into the instrument. The [display patch](../firmware/patches/lcd-st7789v.patch) backports Dinghy 0.6.1 initialization to the pinned base. The [Radio build](../firmware/hub/prepare.py) fetches lwIP 2.2.1 at a fixed revision, embeds the single HTML page and checks the send window. The host suite exercises the same TCP sources on an in-memory network. Run `firmware/tests/run-hub.sh` from the repository root to run this test alone. A first checkout requires network access. It uses the Dinghy toolchain described below. The older router application, its settings and its boot sequence belong to the RC1 build.

With Python Playwright and Chromium installed, run `CHROMIUM=/usr/bin/chromium python3 firmware/tests/browser-radio.py` to check the embedded player offline. The test serves the compressed page with simulated login and station responses. It checks desktop and mobile layout, pairing, help, station search, failed playback, stereo PCM from a local WAV and the stop command.

## Short edit cycle

Run `make resume` first. It prints the latest local commit, the release digest and any candidate digest, the open work and the next checks. Use `make quick` after a batch of edits. It generates fresh tables in a temporary directory and runs the offline smoke tests. It needs Python 3, Node.js 22+ and a C compiler. No GitHub token, SDK or emulator is needed for that step.

| Change | Focused command |
| --- | --- |
| Patterns, synth or effects | `make quick TESTS="studio performance export"` |
| Storage or migration | `make quick TESTS="storage project cities"` |
| Controls or tool navigation | `make quick TESTS="panel lab advanced router usb-playback"` |
| Editor only | `make quick TESTS="cities export"` and the [browser checks](#run-the-tests) |
| Documentation | `make check` |

The quick suites use unoptimized host builds. Run `make test` for the host suite. Build the active image with `make build`. This does not replace the public release manifest. The verification and benchmark commands below require source and manifests for the same build. For a public image, check out its tag and verify the matching release assets. Use `make emulator` for a fresh verification plus the full FM-1 Emu suite. To rerun emulator checks on an existing package matching the manifest, use `make bench`. This does not rebuild source edits. Set `EMU_DIR` for either emulator command.

**Reports.** The terminal shows totals and a short error excerpt. Read the failing job in `build/quick/` or `build/bench/`. Each directory has a `results.json` for its most recent run. A focused run lists just the selected tests. The full host log is `build/host.log`. Use `MDMA_JOBS=1` to run serially on a smaller machine. The default is up to three workers. Timing checks require at least 10% headroom at 60 MHz and 20% at 100 MHz, using unrounded times, plus zero late blocks.

## Reproduce the qualification table

Run `make emulator` to compile, verify the checksum, run host tests and exercise the FM-1 emulator. Once it passes, `make report` prints the workload table and minimum margins for the measured binary. It rejects a missing report, mismatched image, incomplete run or late block. Regenerate the build after source edits. The report checks the binary against the manifest and does not compile the current working tree.

The host tour compares deterministic PCM fingerprints over 19 banks and four scenes under both normal and forced load. The reference comes from RC1 at `4c4b00b`. Investigate any difference before accepting a deliberate change to the sound.

## Listening checks

The example below uses the archived RC1 checkout. The City workload runs both banks at CITY 16 for 32 seconds at each emulator clock. The original Studio workload remains a separate test. Run these optional checks with the browser and analysis dependencies installed.

```sh
git show v0.8.2:docs/backup.html > build/reference.html
MDMA_LISTEN=build/listen MDMA_REFERENCE_EDITOR=build/reference.html node firmware/tests/offline-export.mjs build/prints
python3 firmware/tests/measure-audio.py build/prints > build/audio.json
python3 firmware/tests/browser-editor.py
python3 firmware/tests/browser-audio.py "$EMU_DIR" build/mdma-1.3.0.fwsc --diagnose
```

The optional MDMA_LISTEN folder receives six matched Groove and Tension pairs. Each pair uses the same recipe at 132 beats per minute. Bass, Lead and Both identify which banks are enabled in the full mix.

Browser tests use Python Playwright, Chromium and Firefox. Set CHROMIUM to use a local executable. Audio analysis requires NumPy, SciPy and FFmpeg.

## Choose a command

| Command | What it checks or creates |
| --- | --- |
| `make check` | Offline checks for the work queue and evidence against the selected manifest, local links, GitHub headings, the Firmware Hub cover, the emulator URL and package checksums. |
| `make doctor` | Local tools, sanitizers and cached dependencies. No downloads. |
| `make test` | Host tests for controls, audio, MIDI and saves. No JieLi compiler or SDK required. |
| `make build` | A new firmware package, SHA-256 manifest and memory report in `build/`. |
| `make verify` | Runs `make check`, builds the firmware, compares the active manifest checksum and runs host tests. |
| `make emulator EMU_DIR=/path/to/web/dist` | Builds the current sources, runs host tests and exercises the resulting image in FM-1 Emu. |

On Linux x86-64, install Make, Git, Node.js 22 or later, Python 3.12 with Pillow, a C compiler with AddressSanitizer and UndefinedBehaviorSanitizer, curl, tar, xz and sha256sum. For a clean reproduction, run `make doctor` followed by `make verify`. A failed build can leave earlier output in `build/`. Check the exit status.

## Run the tests

Run `make panel EMU_DIR=/path/to/web/dist` after building. It verifies the image digest and saves native captures under `build/panel/<digest>/`. The standalone LCD script also contains historical workflows for earlier menu layouts.

[Open the 1.2.9 base in FM-1 Emu](https://joakimeriksson.github.io/fm1-emu/?package=https%3A%2F%2Fraw.githubusercontent.com%2Fmdmarinato%2FMDMA%2F3c60fb5f9b1b4b9a260864d24490d21221e7043d%2Fdownloads%2Fv1.2.9%2Fmdma-1.2.9.fwsc&name=MDMA%201.2.9&mhz=100)

For 1.3.0, select the [verified stock file](../downloads/v1.3.0/README.md) in the emulator. The pinned launch link above is for the previous base image.

Use [FM-1 Emu](https://github.com/joakimeriksson/fm1-emu/tree/59842ca) with `jit.js` and `fm1_web.wasm` in the same directory. The [test runner](../firmware/tests/run-all.sh) uses 0.5.7 for audio comparison and POINT migration. It checks dry playback, EQ, rolls, six-layer stress and 24 modulation routes with Scope at both 60 and 100 MHz. Late blocks during editing or playback fail the run.

```sh
export EMU_DIR=/path/to/emulator/web/dist
make emulator
```

For the archived RC1 checkout only, run these commands in the same shell to retain level-matched audio and native 240 × 240 screen captures.

```sh
fw=build/mdma-1.3.0.fwsc
node firmware/tests/compare-audio.mjs "$EMU_DIR" "$fw" "$fw" build/matrix matrix
node firmware/tests/compare-audio.mjs "$EMU_DIR" "$fw" "$fw" build/live live 60
rc3=firmware/tests/fixtures/mdma-0.8.5-rc3.fwsc
for clock in 60 100; do
  node firmware/tests/compare-audio.mjs "$EMU_DIR" "$rc3" "$fw" "build/vs-rc3-$clock" baseline "$clock"
done
git show 9f73799a4dc35c316c46c6a74f46f07ca197e2e2:docs/backup.html > build/rc3.html
MDMA_REFERENCE_EDITOR=build/rc3.html node firmware/tests/offline-export.mjs
node firmware/tests/test-lcd.mjs "$EMU_DIR" "$fw" build/screens
node firmware/tests/test-modes.mjs "$EMU_DIR" "$fw" build/screens
```

See [emulator results](lab.md#emulator-results) for measured limits. The stack reservations in `build/memory.json` do not measure peak use. A successful link archives the FWSC, `dinghy.elf`, `mdma.map`, `dinghy.dis`, memory report, checksum and provenance in `build/symbols/<firmware-sha256>/<evidence-sha256>/`. The second digest identifies the evidence manifest; repeated builds with different evidence retain separate records. The manifest hashes every archived file and records the source revision, dirty flag, dependency revisions and actual tool executable/SDK hashes. A report marked as not matching the active manifest is diagnostic only, not a verified release. A matching image does not establish a physical test. Earlier flat symbol directories are retained. For optional symbol-based emulator tests with multiple differing ELFs for one image, pass the FWSC directly from its exact evidence directory; the test verifies the manifest and ELF digest.

## Stage the next candidate

To try a new version before a manifest exists, run `python3 firmware/build.py build --candidate 0.9.3-rc1` with the intended RC number. Only development builds accept this option. It writes the package, SHA-256 and memory report under `build/`. It does not change a reference hash. Retain earlier packages and checksums separately. Compare independent builds before recording a new candidate, then run `make verify` and `make bench` with the correct emulator directory.

## Stage a numbered release

For an approved numeric version, use `python3 firmware/build.py build --stage-release 1.3.0` with the intended version. This builds a new package with the release identifier. Renaming an RC would leave the test identifier embedded. The staging command only writes build outputs. Compare independent builds before updating the manifest. Use the ordinary `make verify` command to reproduce a published version.

## Reproduce the build

In the archived RC1 build, the [Advanced preparation script](../firmware/advanced/prepare.py) fetches [Audio Router db71f37](https://github.com/maxravedj/fm1-audio-router/tree/db71f370aa3b327e298b818855ba952dd3b9948f) into a temporary checkout, applies the MDMA patch and uses the pinned pi32v2 23.1.5-2 compiler and SDK files under the MDMA cache's `advanced` directory. It exercises both storage writers and packs the runtime code, data and melody tables. Keep [these notices](../firmware/notices/README.md) with test binaries.

Run `make quick TESTS="advanced wifi"` for the interface and simulated network tests. Run `python3 firmware/advanced/prepare.py --check-storage` to fetch the pinned platform and test interrupted writes with a host C compiler. This is also a separate CI check. The archived RC1 emulator run includes the eight return paths and checks instrument flash. For the additional router regressions, use the pinned checkout with `firmware/patches/advanced.patch` applied and run `python3 src/scripts/build_gateway.py --host` followed by `python3 src/scripts/test_gateway.py` from its root. The [router build guide](https://github.com/maxravedj/fm1-audio-router/blob/db71f370aa3b327e298b818855ba952dd3b9948f/docs/BUILD.md) lists optional prerequisites including FFmpeg.

Use [Dinghy](https://github.com/zvenson/dinghy) commit `ea1b6bf5973b11f9b4b806d08155602aaa0b505e`, the JieLi Linux 20260730.1 compiler and [AC79NN SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK) commit `d179b4484759423312073f5fbb232501aa491047`. The repackaged compiler archive has SHA-256 `d3fc3be92cfc07ccb0ac682b3b2e41e4d14593426067e6c3c6e908db2f90c0e0`. [Compiler mirror](https://github.com/DimmKirr/setup-fm1-toolchain/releases/tag/toolchain-20260730.1)

Full builds, test and verification runs use a fresh temporary checkout of the pinned Dinghy commit. GitHub access is required. The first firmware build downloads the compiler archive and three SDK files into `$XDG_CACHE_HOME/mdma` or `~/.cache/mdma`. The [build script](../firmware/build.py) checks their SHA-256 digests before use. To use existing installations, set `JIELI_TOOLCHAIN` and `AC79_SDK` to their root directories. You are responsible for the provenance of a supplied compiler.

If a cached download fails verification, remove that file and retry. Investigate any mismatch before updating the reference digest. Keep published packages and their manifests unchanged. Before testing, confirm the active version with `make resume`. Each [older test package](../downloads/README.md) keeps its checksum and a pinned link to its editor. The [release manifest](../firmware/release.sha256) identifies the 1.3.0 output. Use the [incremental update test](../tools/update-1.3.0/test.py) to compare against a fresh build. The [original incremental manifest](../downloads/v1.3.0/SHA256SUMS-RELEASE.txt) covers the two update tools, their guide, license and browser ZIP. The [stock asset manifest](../downloads/v1.3.0/SHA256SUMS-STOCK.txt) covers the complete 1.3.0 stock release and its attachments. Keep images with changed SDK inputs, alternate profiles or the native-radio runtime local until their separate distribution review is complete.

For debugging, run `./firmware/prepare-dinghy.sh ../dinghy` with an unused destination. The [preparation script](../firmware/prepare-dinghy.sh) applies the platform patch and generates the tables in that checkout.

## City Designer renderer

The standalone HTML embeds the same C engine compiled for WebAssembly with Zig 0.13.0. Use a clean prepared checkout after changing firmware code. This rebuilds the embedded module and checks synchronized WAV and MIDI output. The optional analysis step uses Python with NumPy and SciPy plus FFmpeg on PATH.

```sh
./firmware/prepare-dinghy.sh ../dinghy-render
mkdir -p build
firmware/tools/build-renderer.sh ../dinghy-render build/mdma.wasm
python3 firmware/tools/embed-renderer.py build/mdma.wasm
node firmware/tests/offline-export.mjs build/prints
python3 firmware/tests/measure-audio.py build/prints > build/analysis.json
```

For browser checks, install Python Playwright with Chromium and Firefox. Set `CHROMIUM` to use an existing Chromium executable. Run `python3 firmware/tests/browser-editor.py` to test the standalone editor with its HTML served from memory and the network disabled. It checks A/B playback, undo and redo, six stems, MIDI and mobile width.

Run `python3 firmware/tests/browser-audio.py "$EMU_DIR" "$fw"`. This checks the producer in each browser with no audio device. Test actual Web Audio playback separately.

## Source layout

| Directory | Contents |
| --- | --- |
| [firmware/src](../firmware/src) | FM-1 entry point, panel, LCD renderers, fixed-point audio, storage and MIDI |
| [firmware/patches](../firmware/patches) | Platform hooks, USB identity and packaging changes for the pinned Dinghy checkout |
| [firmware/tools](../firmware/tools) | Pattern and DSP table generators |
| [firmware/tests](../firmware/tests) | C host suites, reference comparisons, emulator checks and City Designer fixtures |

Edit the sources in this repository. The generated checkout is disposable. After changing city defaults or drum tables, regenerate the data embedded in City Designer. Use a fresh destination so the generated headers match your edits.

```sh
mkdir -p build
work=$(mktemp -d)
./firmware/prepare-dinghy.sh "$work/dinghy"
cc -O1 -std=gnu11 -I"$work/dinghy/firmware/src" firmware/tests/city-data.c -o build/mdma-city-data
node firmware/tests/city-data.mjs build/mdma-city-data --update
make test
```

[Performance tools](lab.md) · [Documentation](README.md)

## Publish a verified tag

For a suffixed test tag such as `v0.8.1-rc1`, use the GitHub pre-release flag and leave the latest stable designation unchanged. Verify the asset against `firmware/candidate.sha256` and the matching manifest under `downloads/`. Retest the final numbered build after approval. The automated publisher currently accepts numeric tags only.

For 1.3.0, the [full stock release](../downloads/v1.3.0/README.md) preserves the incremental downloads and original tag. The dedicated stock job checks the existing release, builds from the exact [source kit](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/MDMA-1.3.0-source.zip), compares the result to the approved image and only adds missing, pinned assets. See the [local source kit instructions](../tools/stock-1.3.0/NOTICES.md#rebuild-and-install).

For a future authorized full-image numeric tag, in Actions open **Publish verified FM-1 firmware or attach checksum** on main. Enter the existing tag and choose `release` for an official release, `prerelease` for a test build or `checksum` to attach a missing manifest. The publishing workflow checks the tagged package against both manifests before uploading the firmware, City Designer and SHA256SUMS. Run **Firmware download** afterwards to compare the public files with the repository.
