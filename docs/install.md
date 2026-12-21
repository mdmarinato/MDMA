# Install MDMA on the M-VAVE FM-1

## Test MDMA 0.9.6

[Download the test firmware](https://raw.githubusercontent.com/mdmarinato/MDMA/cb4c17eb6edf0e34e93fba409123833eed398c20/downloads/v0.9.6/mdma-0.9.6.fwsc) · [Save the matching editor as backup.html](https://raw.githubusercontent.com/mdmarinato/MDMA/cb4c17eb6edf0e34e93fba409123833eed398c20/docs/backup.html) · [Test notes](../downloads/v0.9.6/README.md)

Back up your cities and keep the original JSON. Use the FM-1 updater's local file picker and verify `FM-1_63770001`. Start with MASTER low. Select the downloaded file explicitly, since the catalog can offer the stable version. Compare SHA-256 with the two values below. The test [checksum file](../downloads/v0.9.6/SHA256SUMS) uses a path relative to the repository root.

```text
98805e7a69e6929796c48cf3db67e762b17114c1ac666a493c938384249ff51f  mdma-0.9.6.fwsc
417fc30fa7008ba85560f6197c9b0491e548dda2f89228b6b583602f1d2c9be6  backup.html
```

## Stable firmware

**[Download mdma-0.8.5.fwsc](https://github.com/mdmarinato/MDMA/releases/download/v0.8.5/mdma-0.8.5.fwsc)** · Stable 0.8.5 · [SHA-256](https://github.com/mdmarinato/MDMA/releases/download/v0.8.5/SHA256SUMS) · [Install over USB](#install-over-usb) · [Recovery](#recovery)

[Back up your cities](backup.md) before updating. Keep the original JSON and previous firmware. CITY BACKUP is stored separately. If you are upgrading from 0.6.2, read the [reset warning](backup.md#reset-warning-for-062).

## Verify the download

Save the firmware and SHA256SUMS in the same folder. Open a terminal there. Run the command for your system.

### Windows PowerShell

```powershell
Get-FileHash -Path .\mdma-0.8.5.fwsc -Algorithm SHA256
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

### Verify City Designer

Optional download · [City Designer](https://github.com/mdmarinato/MDMA/releases/download/v0.8.5/MDMA-City-Designer-0.8.5.html)

The release file `SHA256SUMS` covers the firmware. Before opening `MDMA-City-Designer-0.8.5.html`, compare its SHA-256 with the digest below.

```text
37bb1b6449602731499f3a7a9d9b884484a2381bfd0c82cb7369b2054e66489f  MDMA-City-Designer-0.8.5.html
```

Use `Get-FileHash .\MDMA-City-Designer-0.8.5.html` in PowerShell, `shasum -a 256 MDMA-City-Designer-0.8.5.html` on macOS or `sha256sum MDMA-City-Designer-0.8.5.html` on Linux. Stop if the hash differs.

## Install over USB

For the 0.9.6 test, use the file above in place of the stable package in step 2.

1. Connect the FM-1 over USB and open the [FM-1 Firmware Hub](https://thefirmwarehub.com/firmware/mdma).
2. Check the version shown by the Hub. If its catalog still lists an earlier release, choose the verified `mdma-0.8.5.fwsc` file from GitHub in the updater. Stop if the target version differs.
3. After installation, check for the USB product name `MDMA FM-1` and updater ID `FM-1_63770001`.

A key press or encoder turn skips the startup animation. Check the [device checklist](hardware.md) after installing.

## Recovery

If you saved in MGR7, follow the [rollback procedure](production.md#step-memory-and-migration) while 0.8.5 is still installed. To return to [0.5.7](../downloads/v0.5.7/README.md), use its own package, checksum and [controls](https://github.com/mdmarinato/MDMA/blob/v0.5.7/docs/controls.md). Older firmware may reject newer steps, rules and parameter locks. Keep the original backup from before the upgrade.

Dinghy documents a USB rescue mode. Hold **OCT−** while turning on the FM-1 to enter it. Then select the official M-VAVE firmware package for your device in the updater. Returning to stock V16 and compatibility with stock V15 and V16 still need to be checked on a physical FM-1. [Dinghy recovery reference](https://github.com/zvenson/dinghy/tree/ea1b6bf5973b11f9b4b806d08155602aaa0b505e)
