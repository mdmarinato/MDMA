# Install MDMA on the M-VAVE FM-1

[0.9.9 Beta](https://github.com/mdmarinato/MDMA/releases/tag/v0.9.9) · [Changes](../CHANGELOG.md) · [City Designer](https://github.com/mdmarinato/MDMA/releases/download/v0.9.9/MDMA-City-Designer-0.9.9.html) · [Verification](qualification.md)

## Verify 0.9.9 Beta

**[0.9.9 Beta · Latest](https://github.com/mdmarinato/MDMA/releases/tag/v0.9.9)** · [Firmware](https://github.com/mdmarinato/MDMA/releases/download/v0.9.9/mdma-0.9.9.fwsc) · [SHA-256](https://github.com/mdmarinato/MDMA/releases/download/v0.9.9/SHA256SUMS) · [Physical test checklist](https://github.com/mdmarinato/MDMA/releases/download/v0.9.9/CHECKLIST-FM1.md)

[Back up your cities](backup.md). Compare the result with the **mdma-0.9.9.fwsc** line in SHA256SUMS. The RC1 uses the same filename with a different digest. Stop if the values differ.

- PowerShell — `Get-FileHash .\mdma-0.9.9.fwsc -Algorithm SHA256`
- macOS — `shasum -a 256 mdma-0.9.9.fwsc`
- Linux — `sha256sum mdma-0.9.9.fwsc`

The full manifest checks all five downloads. After putting the files from the
same release in one folder, run `sha256sum -c SHA256SUMS` on Linux or
`shasum -a 256 -c SHA256SUMS` on macOS. Never use a different release’s manifest. [Install over USB](#install-over-usb) after verifying the firmware.

## Archived test MDMA 0.9.6

[Download the test firmware](https://raw.githubusercontent.com/mdmarinato/MDMA/62b3aec1608df891f9dd2e9c142e5fec4f1f2284/downloads/v0.9.6/mdma-0.9.6.fwsc) · [Save the matching editor as backup.html](https://raw.githubusercontent.com/mdmarinato/MDMA/62b3aec1608df891f9dd2e9c142e5fec4f1f2284/docs/backup.html) · [Test notes](../downloads/v0.9.6/README.md)

Back up your cities and keep the original JSON. Use the FM-1 updater's local file picker and verify `FM-1_63770001`. Start with MASTER low. Select the downloaded file explicitly, since the catalog can offer the stable version. Compare SHA-256 with the two values below. The test [checksum file](../downloads/v0.9.6/SHA256SUMS) uses a path relative to the repository root.

```text
ecaa6ef13ac8a30b6bee732f5a35057b11112d40c9c9f7741a9b049195121531  mdma-0.9.6.fwsc
e1b55ea4e83e6e8497cc0db83047c2beabab35c6b5a607b40cbf171c652f018d  backup.html
```

## Stable firmware

**[Download mdma-0.8.5.fwsc](https://github.com/mdmarinato/MDMA/releases/download/v0.8.5/mdma-0.8.5.fwsc)** · Stable 0.8.5 · [SHA-256](https://github.com/mdmarinato/MDMA/releases/download/v0.8.5/SHA256SUMS) · [Install over USB](#install-over-usb) · [Recovery](#recovery)

[Back up your cities](backup.md) before updating. Keep the original JSON and previous firmware. CITY BACKUP is stored separately. If you are upgrading from 0.6.2, read the [reset warning](backup.md#reset-warning-for-062).

## Verify the download

These commands are for 0.8.5 only.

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

1. Connect the FM-1 over USB and open the [FM-1 Firmware Hub](https://thefirmwarehub.com/firmware/mdma).
2. Select the verified local file for your version (`mdma-0.9.9.fwsc` for the beta or `mdma-0.8.5.fwsc` for the previous stable build). Confirm the FM-1 target and version before writing.
3. After installation, check for the USB product name `MDMA FM-1` and updater ID `FM-1_63770001`.

A key press or encoder turn skips the startup animation. Check the [device checklist](hardware.md) after installing.

## Recovery

If you saved in MGR7, follow the [rollback procedure](production.md#step-memory-and-migration) while 0.8.5 is still installed. To return to [0.5.7](../downloads/v0.5.7/README.md), use its own package, checksum and [controls](https://github.com/mdmarinato/MDMA/blob/v0.5.7/docs/controls.md). Older firmware may reject newer steps, rules and parameter locks. Keep the original backup from before the upgrade.

Dinghy documents a USB rescue mode. Hold **OCT−** while turning on the FM-1 to enter it. Then select the official M-VAVE firmware package for your device in the updater. Returning to stock V16 and compatibility with stock V15 and V16 still need to be checked on a physical FM-1. [Dinghy recovery reference](https://github.com/zvenson/dinghy/tree/ea1b6bf5973b11f9b4b806d08155602aaa0b505e)
