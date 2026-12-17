# Install MDMA on the M-VAVE FM-1

[Firmware 0.8.1](https://github.com/mdmarinato/MDMA/releases/download/v0.8.1/mdma-0.8.1.fwsc) · [SHA256SUMS](https://github.com/mdmarinato/MDMA/releases/download/v0.8.1/SHA256SUMS) · [City Designer](https://github.com/mdmarinato/MDMA/releases/download/v0.8.1/MDMA-City-Designer-0.8.1.html)

[Back up your cities](backup.md) before updating. Keep the original JSON and previous firmware. POINT is stored separately. If you are upgrading from 0.6.2, read the [reset warning](backup.md#reset-warning-for-062).

## Verify the download

Save the firmware and SHA256SUMS in the same folder. Open a terminal there. Run the command for your system.

### Windows PowerShell

```powershell
Get-FileHash -Path .\mdma-0.8.1.fwsc -Algorithm SHA256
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
2. Check the version shown by the Hub. If its catalog still lists an earlier release, choose the verified `mdma-0.8.1.fwsc` file from GitHub in the updater. Stop if the target version differs.
3. After installation, check for the USB product name `MDMA FM-1` and updater ID `FM-1_63770001`.

The 0.8.1 startup works on a physical FM-1 and in FM-1 Emu. Press a key or turn an encoder to skip it. See the [hardware checklist](hardware.md) for further tests, including recovery.

## Recovery

For the previous stable version, download [0.7.7](https://github.com/mdmarinato/MDMA/releases/tag/v0.7.7). To return to [0.5.7](../downloads/v0.5.7/README.md), use its own package, checksum and [controls](https://github.com/mdmarinato/MDMA/blob/v0.5.7/docs/controls.md). Older firmware may reject newer steps, rules and parameter locks. Keep the original backup from before the upgrade.

Dinghy documents a USB rescue mode. Hold **OCT−** while turning on the FM-1 to enter it. Then select the official M-VAVE firmware package for your device in the updater. Returning to stock V16 and compatibility with stock V15 and V16 still need to be checked on a physical FM-1. [Dinghy recovery reference](https://github.com/zvenson/dinghy/tree/ea1b6bf5973b11f9b4b806d08155602aaa0b505e)
