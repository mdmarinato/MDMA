# Build MDMA 0.7.0

Use [Dinghy](https://github.com/zvenson/dinghy) commit `ea1b6bf5973b11f9b4b806d08155602aaa0b505e`, the JieLi Linux 20260730.1 compiler and [AC79NN SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK) commit `d179b4484759423312073f5fbb232501aa491047`. The repackaged compiler archive has SHA-256 `d3fc3be92cfc07ccb0ac682b3b2e41e4d14593426067e6c3c6e908db2f90c0e0`. [Compiler mirror](https://github.com/DimmKirr/setup-fm1-toolchain/releases/tag/toolchain-20260730.1)

## Build from the repository root

On Linux x86-64, install Make, Git, Node.js 22 or later, Python 3 with Pillow, a C compiler with AddressSanitizer and UndefinedBehaviorSanitizer, curl, tar and xz. Run these commands from the MDMA checkout.

```sh
make doctor
make verify
(cd build && sha256sum -c SHA256SUMS)
```

| Command | Result |
| --- | --- |
| `make doctor` | Checks local tools, sanitizer support and any existing managed downloads without network access. |
| `make build` | Compiles the working tree for FM-1 and writes the package and its SHA-256 to `build/`. Use this while changing firmware. |
| `make test` | Runs host tests without the JieLi compiler or SDK. |
| `make verify` | Compares the compiled package with [the lab fingerprint](../firmware/release.sha256) and runs host tests before copying output. |
| `make emulator EMU_DIR=/path/to/web/dist` | Compiles the working tree, runs host tests and checks the new package in the FM-1 emulator. |

Every build or test uses a fresh temporary checkout of the pinned Dinghy commit. GitHub access is required. The first firmware build downloads the compiler archive and three SDK files into `$XDG_CACHE_HOME/mdma` or `~/.cache/mdma`. The [build script](../firmware/build.py) checks their SHA-256 digests before use. To use existing installations, set `JIELI_TOOLCHAIN` and `AC79_SDK` to their root directories. You are responsible for the provenance of a supplied compiler.

After a failure the previous successful package may still be in `build/`. Check the command exit status. If a cached file fails verification, remove that specific file and retry. Investigate any release mismatch before updating the reference digest.

A successful build writes `build/memory.json` with the package digest, linker region sizes, stack reservations and selected symbols. Inspect the [measured limits](lab.md#emulator-results) before changing buffer sizes. Stack reservations do not measure peak stack use.

## Manual build for debugging

Install Git, Node.js 22, Python 3 with Pillow, and a C compiler with AddressSanitizer and UndefinedBehaviorSanitizer. From the MDMA repository root, run the preparation script to fetch the pinned Dinghy revision, apply the small platform patch, copy the MDMA sources and tools and generate the tables. Choose a new directory for Dinghy.

```sh
export PKG="$PWD"
"$PKG/firmware/prepare-dinghy.sh" ../dinghy
cd ../dinghy
```

## Build the firmware package

Install the JieLi toolchain and AC79NN SDK specified above. Replace the paths with your local installations and run from the prepared Dinghy checkout.

```sh
JIELI_TOOLCHAIN=/path/to/toolchain AC79_SDK=/path/to/sdk ./build.sh --release 0.7.0
(cd build && sha256sum -c "$PKG/firmware/release.sha256")
```

## Run the tests

From the same patched Dinghy checkout, run the host tests for patterns, synthesis, controls, storage and MIDI. GitHub Actions uses the same preparation script and test runner. This step needs no JieLi toolchain, SDK or FM-1.

```sh
"$PKG/firmware/tests/run-all.sh"
```

The optional [FM-1 emulator](https://github.com/joakimeriksson/fm1-emu) checks run against the new build. Pass the directory with `jit.js` and `fm1_web.wasm`. The runner uses 0.5.7 for audio comparisons and the POINT upgrade test.

```sh
"$PKG/firmware/tests/run-all.sh" /path/to/emulator/web/dist build/mdma-0.7.0.fwsc
```

The runner checks dry playback, EQ, rolls, the six-layer stress case and 24 modulation routes with Scope at both 60 and 100 MHz. Each test fails on a late block during editing or playback. For a separate pair of RMS-matched WAVs with modulation off and on, run the following command from the prepared checkout.

```sh
fw=build/mdma-0.7.0.fwsc
node "$PKG/firmware/tests/compare-audio.mjs" /path/to/emulator/web/dist "$fw" "$fw" build/matrix matrix
```

To record the native 240 × 240 screens, run the LCD test directly.

```sh
node "$PKG/firmware/tests/test-lcd.mjs" /path/to/emulator/web/dist build/mdma-0.7.0.fwsc /tmp/mdma-screens
```

## Source layout

| Directory | Contents |
| --- | --- |
| [firmware/src](../firmware/src) | FM-1 entry point, panel, LCD renderers, fixed-point audio, storage and MIDI |
| [firmware/patches](../firmware/patches) | Platform hooks, USB identity and packaging changes for the pinned Dinghy checkout |
| [firmware/tools](../firmware/tools) | Pattern and DSP table generators |
| [firmware/tests](../firmware/tests) | C host suites, reference comparisons, emulator checks and City Designer fixtures |

Edit the sources in this repository. The generated checkout is disposable. After changing city defaults or drum tables, regenerate the data embedded in City Designer and run the suite again.

```sh
cc -O1 -std=gnu11 -Ifirmware/src "$PKG/firmware/tests/city-data.c" -o /tmp/mdma-city-data
node "$PKG/firmware/tests/city-data.mjs" /tmp/mdma-city-data --update
```

[Release notes](lab.md) · [Documentation](README.md)
