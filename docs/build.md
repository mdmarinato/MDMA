# Build MDMA 0.6.0

Use [Dinghy](https://github.com/zvenson/dinghy) commit `ea1b6bf5973b11f9b4b806d08155602aaa0b505e`, the JieLi Linux 20260730.1 compiler and [AC79NN SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK) commit `d179b4484759423312073f5fbb232501aa491047`. The repackaged compiler archive has SHA-256 `d3fc3be92cfc07ccb0ac682b3b2e41e4d14593426067e6c3c6e908db2f90c0e0`. [Compiler mirror](https://github.com/DimmKirr/setup-fm1-toolchain/releases/tag/toolchain-20260730.1)

## Prepare the source

Install Git, Node.js 22, Python 3 with Pillow, and a C compiler with AddressSanitizer and UndefinedBehaviorSanitizer. From the MDMA repository root, run the preparation script to fetch the pinned Dinghy revision, apply the small platform patch, copy the MDMA sources and tools and generate the tables. Choose a new directory for Dinghy.

```sh
export PKG="$PWD"
"$PKG/firmware/prepare-dinghy.sh" ../dinghy
cd ../dinghy
```

## Build the firmware package

Install the JieLi toolchain and AC79NN SDK specified above. Replace the paths with your local installations and run from the prepared Dinghy checkout.

```sh
JIELI_TOOLCHAIN=/path/to/toolchain AC79_SDK=/path/to/sdk ./build.sh --release 0.6.0
echo "abf7d449e720467b2a35f377809c8c2e71c2d31c7e720a83cc9e9f0bd915c556  build/mdma-0.6.0.fwsc" | sha256sum -c -
```

## Run the tests

From the same patched Dinghy checkout, run the host tests for patterns, synthesis, controls, storage and MIDI. GitHub Actions uses the same preparation script and test runner. This step needs no JieLi toolchain, SDK or FM-1.

```sh
"$PKG/firmware/tests/run-all.sh"
```

The optional [FM-1 emulator](https://github.com/joakimeriksson/fm1-emu) checks run against the new build. Pass the directory with `jit.js` and `fm1_web.wasm`. The runner uses the previous 0.5.7 package only as a source of saved POINT data for the upgrade test.

```sh
"$PKG/firmware/tests/run-all.sh" /path/to/emulator/web/dist build/mdma-0.6.0.fwsc
```

To record the native 240 × 240 screens, run the LCD test directly.

```sh
node "$PKG/firmware/tests/test-lcd.mjs" /path/to/emulator/web/dist build/mdma-0.6.0.fwsc /tmp/mdma-screens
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

[Candidate notes](release-0.6.0.md) · [Documentation](README.md)
