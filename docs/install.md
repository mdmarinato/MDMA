# Install MDMA on the M-VAVE FM-1

1. If you already use MDMA, [back up your cities](../README.md#back-up-and-restore-cities).
2. Download [mdma-0.5.7.fwsc](https://github.com/mdmarinato/MDMA/releases/download/v0.5.7/mdma-0.5.7.fwsc) and compare its SHA-256 with the [published checksum](../downloads/v0.5.7/SHA256SUMS). On Linux, run `sha256sum mdma-0.5.7.fwsc`. On macOS, run `shasum -a 256 mdma-0.5.7.fwsc`. On Windows PowerShell, run `Get-FileHash mdma-0.5.7.fwsc -Algorithm SHA256`.
3. Connect the FM-1 over USB and follow the updater prompts in the [FM-1 Firmware Hub](https://thefirmwarehub.com). After installation, check the USB product name `MDMA FM-1` and updater ID `FM-1_63620001`.

Physical USB enumeration and installation or update transitions are awaiting confirmation for this build. See the [0.5.7 release notes](https://github.com/mdmarinato/MDMA/releases/tag/v0.5.7).

## Recovery

Dinghy documents USB rescue by holding **OCT−** while powering on the FM-1. From the updater, use the official M-VAVE firmware package for the FM-1. The return to stock V16 and compatibility with V15/V16 still require a device check. [Dinghy recovery reference](https://github.com/zvenson/dinghy/tree/ea1b6bf5973b11f9b4b806d08155602aaa0b505e)
