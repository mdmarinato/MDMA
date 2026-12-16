# Install MDMA on the M-VAVE FM-1

## Choose a version

If you already use MDMA, [back up your cities](backup.md) and keep the original JSON. Older firmware may reject newer step edits, rules and parameter locks. POINT is stored separately.

Download both files from **one row** into a new folder. Both releases use the same checksum filename.

| Release | Firmware | Checksum |
| --- | --- | --- |
| [0.5.7 stable](../downloads/v0.5.7/README.md) | [mdma-0.5.7.fwsc](https://github.com/mdmarinato/MDMA/releases/download/v0.5.7/mdma-0.5.7.fwsc) | [SHA256SUMS](https://github.com/mdmarinato/MDMA/releases/download/v0.5.7/SHA256SUMS) |
| [0.6.2 pre-release](release-0.6.2.md) | [mdma-0.6.2.fwsc](https://github.com/mdmarinato/MDMA/releases/download/v0.6.2/mdma-0.6.2.fwsc) | [SHA256SUMS](https://github.com/mdmarinato/MDMA/releases/download/v0.6.2/SHA256SUMS) |

## Verify the download

Open a terminal in the folder containing both files. Run the command for your system.

### Windows PowerShell

```powershell
Get-FileHash -Path .\mdma-*.fwsc -Algorithm SHA256
Get-Content -Path .\SHA256SUMS
```

Compare the hash for the firmware file with the hash beside the same filename in `SHA256SUMS`. Uppercase and lowercase letters are equivalent.

### macOS

```sh
shasum -a 256 -c SHA256SUMS
```

### Linux

```sh
sha256sum -c SHA256SUMS
```

On macOS and Linux, look for the firmware filename followed by `OK`. **Stop if verification fails** on any system. Download both files again from the same release.

## Install over USB

1. Connect the FM-1 over USB and open the [FM-1 Firmware Hub](https://thefirmwarehub.com/firmware/mdma).
2. Follow the updater prompts with the verified `.fwsc` file.
3. After installation, check for the USB product name `MDMA FM-1` and updater ID `FM-1_63620001`.

USB detection, first-time installation and upgrades still need testing on a physical FM-1.

## Recovery

Dinghy documents a USB rescue mode. Hold **OCT−** while turning on the FM-1 to enter it. Then select the official M-VAVE firmware package for your device in the updater. Returning to stock V16 and compatibility with stock V15 and V16 still need to be checked on a physical FM-1. [Dinghy recovery reference](https://github.com/zvenson/dinghy/tree/ea1b6bf5973b11f9b4b806d08155602aaa0b505e)
