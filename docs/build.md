# Build MDMA 0.5.7

Use [Dinghy](https://github.com/zvenson/dinghy) commit `ea1b6bf5973b11f9b4b806d08155602aaa0b505e`, the JieLi Linux 20260730.1 compiler and [AC79NN SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK) commit `d179b4484759423312073f5fbb232501aa491047`. The repackaged compiler archive has SHA-256 `d3fc3be92cfc07ccb0ac682b3b2e41e4d14593426067e6c3c6e908db2f90c0e0`. [Compiler mirror](https://github.com/DimmKirr/setup-fm1-toolchain/releases/tag/toolchain-20260730.1)

## Prepare the source

Install Git, Node.js 22, Python 3 with Pillow, and a C compiler with AddressSanitizer and UndefinedBehaviorSanitizer. From the MDMA repository root, run the preparation script to fetch the pinned Dinghy revision, apply both patches and generate the tables. Choose a new directory for Dinghy.

```sh
export PKG="$PWD"
"$PKG/firmware/prepare-dinghy.sh" ../dinghy
cd ../dinghy
```

## Build the firmware package

Install the JieLi toolchain and AC79NN SDK specified above. Replace the paths with your local installations and run from the prepared Dinghy checkout.

```sh
JIELI_TOOLCHAIN=/path/to/toolchain AC79_SDK=/path/to/sdk ./build.sh --release 0.5.7
echo "5fc26273afbb15f0fd720ffc3c3e876d443c14688d5d178c03b7fd2fc512fbb8  build/mdma-0.5.7.fwsc" | sha256sum -c -
```

## Run the tests

From the same patched Dinghy checkout, run the host tests for patterns, synthesis, controls, storage and MIDI. GitHub Actions uses the same preparation script and test runner. This step needs no JieLi toolchain, SDK or FM-1.

```sh
"$PKG/firmware/tests/run-all.sh"
```

The optional LCD and audio tests run the archived 0.5.6-alpha firmware in an emulator. Fetch its tag and pass the directory that contains the emulator’s `jit.js` and `fm1_web.wasm` files.

```sh
git -C "$PKG" fetch origin tag v0.5.6-alpha
"$PKG/firmware/tests/run-all.sh" /path/to/emulator/web/dist
```
