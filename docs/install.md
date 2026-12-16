# Install MDMA on the M-VAVE FM-1

1. If you already use MDMA, [back up your cities](backup.md).
2. Download the pre-release [mdma-0.6.2.fwsc](https://github.com/mdmarinato/MDMA/releases/download/v0.6.2/mdma-0.6.2.fwsc) and [SHA256SUMS](https://github.com/mdmarinato/MDMA/releases/download/v0.6.2/SHA256SUMS) into the same folder. In that folder, run `sha256sum -c SHA256SUMS` on Linux or `shasum -a 256 -c SHA256SUMS` on macOS. On Windows, run `Get-FileHash mdma-0.6.2.fwsc -Algorithm SHA256` in PowerShell and compare the digest with the downloaded file. Stop if verification fails.
3. Connect the FM-1 over USB and follow the updater prompts in the [FM-1 Firmware Hub](https://thefirmwarehub.com). After installation, check the USB product name `MDMA FM-1` and updater ID `FM-1_63620001`.

USB detection, first-time installation and upgrading from an earlier firmware still need to be checked on a physical FM-1. See the [0.6.2 release notes](https://github.com/mdmarinato/MDMA/releases/tag/v0.6.2).

Keep a copy of the original JSON. POINT is stored separately. Older firmware may reject saves with new step edits. [Previous release and installation instructions](../downloads/v0.5.7/README.md)

## Recovery

Dinghy documents a USB rescue mode. Hold **OCT−** while turning on the FM-1 to enter it. Then select the official M-VAVE firmware package for your device in the updater. Returning to stock V16 and compatibility with stock V15 and V16 still need to be checked on a physical FM-1. [Dinghy recovery reference](https://github.com/zvenson/dinghy/tree/ea1b6bf5973b11f9b4b806d08155602aaa0b505e)
