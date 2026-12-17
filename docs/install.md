# Install MDMA on the M-VAVE FM-1

**This guide covers the public 0.6.2 pre-release.** Keep the [0.7.0 lab](lab.md) in the emulator. Its checksum and updater ID are different.

## Download MDMA 0.6.2

**One firmware includes both display skins.** Use **REC in LIST** to change the appearance after installation. The sound engine, menus, controls and saves are shared.

If you already use MDMA, [back up your cities](backup.md) and keep the original JSON. POINT is stored separately. Read the [0.6.2 reset warning](backup.md#reset-warning-for-062) before resetting generated cities.

Download [mdma-0.6.2.fwsc](https://raw.githubusercontent.com/mdmarinato/MDMA/v0.6.2/downloads/v0.6.2/mdma-0.6.2.fwsc) and [release.sha256](https://raw.githubusercontent.com/mdmarinato/MDMA/v0.6.2/firmware/release.sha256) into a new folder. Use **Save link as** if the checksum opens in the browser. Both files come from the published v0.6.2 tag.

## Verify the download

Open a terminal in the folder containing both files. Run the command for your system.

### Windows PowerShell

```powershell
Get-FileHash -Path .\mdma-0.6.2.fwsc -Algorithm SHA256
Get-Content -Path .\release.sha256
```

Compare the hash for the firmware file with the hash beside the same filename in `release.sha256`. Uppercase and lowercase letters are equivalent.

### macOS

```sh
shasum -a 256 -c release.sha256
```

### Linux

```sh
sha256sum -c release.sha256
```

On macOS and Linux, look for the firmware filename followed by `OK`. **Stop if verification fails** on any system. Download both files again using the links above.

## Install over USB

1. Connect the FM-1 over USB and open the [FM-1 Firmware Hub](https://thefirmwarehub.com/firmware/mdma).
2. Follow the updater prompts with the verified `.fwsc` file.
3. After installation, check for the USB product name `MDMA FM-1` and updater ID `FM-1_63620001`.

USB detection, first-time installation and upgrades still need testing on a physical FM-1.

## Recovery

To return to [0.5.7](../downloads/v0.5.7/README.md), use its own package, checksum and [controls](https://github.com/mdmarinato/MDMA/blob/v0.5.7/docs/controls.md). Older firmware may reject newer steps, rules and parameter locks. Keep the original backup from before the upgrade.

Dinghy documents a USB rescue mode. Hold **OCT−** while turning on the FM-1 to enter it. Then select the official M-VAVE firmware package for your device in the updater. Returning to stock V16 and compatibility with stock V15 and V16 still need to be checked on a physical FM-1. [Dinghy recovery reference](https://github.com/zvenson/dinghy/tree/ea1b6bf5973b11f9b4b806d08155602aaa0b505e)
