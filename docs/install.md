# Install MDMA on the M-VAVE FM-1

[Download MDMA 0.8.0](../downloads/v0.8.0/README.md) · [Visual guide](screens.md)

**Before updating**, export the original cities with [City Designer](backup.md). Keep that JSON and your previous firmware package. POINT is stored separately. If upgrading from 0.6.2, [avoid resetting edited generated cities](backup.md#reset-warning-for-062).

## Download MDMA 0.8.0

Use **Download raw file** for [mdma-0.8.0.fwsc](../downloads/v0.8.0/mdma-0.8.0.fwsc) and [SHA256SUMS](../firmware/release.sha256) in the same folder. Name the checksum file SHA256SUMS. Use **Save link as** if the checksum opens in the browser. The [HTML editor](backup.html) is optional.

## Verify the download

Open a terminal in the folder containing both files. Run the command for your system.

### Windows PowerShell

```powershell
Get-FileHash -Path .\mdma-0.8.0.fwsc -Algorithm SHA256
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

On macOS and Linux, look for the firmware filename followed by `OK`. **Stop if verification fails** on any system. Download both files again using the links above.

## Install over USB

1. Connect the FM-1 over USB and open the [FM-1 Firmware Hub](https://thefirmwarehub.com/firmware/mdma).
2. Follow the updater prompts with the verified `.fwsc` file.
3. After installation, check for the USB product name `MDMA FM-1` and updater ID `FM-1_63770001`.

A user confirmed successful operation on an FM-1. See the [hardware checklist](hardware.md) for further tests, including recovery.

## Recovery

To return to [0.5.7](../downloads/v0.5.7/README.md), use its own package, checksum and [controls](https://github.com/mdmarinato/MDMA/blob/v0.5.7/docs/controls.md). Older firmware may reject newer steps, rules and parameter locks. Keep the original backup from before the upgrade.

Dinghy documents a USB rescue mode. Hold **OCT−** while turning on the FM-1 to enter it. Then select the official M-VAVE firmware package for your device in the updater. Returning to stock V16 and compatibility with stock V15 and V16 still need to be checked on a physical FM-1. [Dinghy recovery reference](https://github.com/zvenson/dinghy/tree/ea1b6bf5973b11f9b4b806d08155602aaa0b505e)
