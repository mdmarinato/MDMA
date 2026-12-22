# Install MDMA 1.2.5 on the M-VAVE FM-1

[Release](https://github.com/mdmarinato/MDMA/releases/tag/v1.2.5) · [Firmware](https://github.com/mdmarinato/MDMA/releases/download/v1.2.5/mdma-1.2.5.fwsc) · [SHA-256](https://github.com/mdmarinato/MDMA/releases/download/v1.2.5/SHA256SUMS) · [Changes](../CHANGELOG.md) · [Verification](qualification.md)

**[Back up your cities](backup.md) before updating.** Keep the original JSON and a verified copy of your previous firmware. Record SAMPLE and VOCAL performances separately. USB project backups exclude session audio, modulation and the separate CITY BACKUP slot. A factory reset is unnecessary. If upgrading from 0.6.2, read the [reset warning](backup.md#reset-warning-for-062).

The maintainer authorized the 1.2.5 replacement without waiting for a new bench session. The software test results are separate from physical FM-1 checks. Use a spare set and keep MASTER low. PLAY can start the drums with an empty SAMPLE selected.

## Verify the download

`SHA256SUMS` covers the firmware. The companion HTML hashes are below. [SHA256SUMS-ALL.txt](https://github.com/mdmarinato/MDMA/releases/download/v1.2.5/SHA256SUMS-ALL.txt) covers the complete 1.2.5 release set. The [physical checklist](hardware.md) and [change history](../CHANGELOG.md) are maintained in the repository.

Compare your firmware result with the 1.2.5 release manifest. Stop if either the filename or hash differs. Download the file again from the same release. Do not substitute an archived build or release candidate.

```text
25af7b97c4fa69b33f0fe393e4731537a5526d04dc85537502ced7fc2785e403  mdma-1.2.5.fwsc
```

- Windows PowerShell — `Get-FileHash .\mdma-1.2.5.fwsc -Algorithm SHA256`
- macOS — `shasum -a 256 mdma-1.2.5.fwsc`
- Linux — `sha256sum mdma-1.2.5.fwsc`

### Verify City Designer

Save [City Designer](https://github.com/mdmarinato/MDMA/releases/download/v1.2.5/MDMA-City-Designer-1.2.5.html) and [Live Visual](https://github.com/mdmarinato/MDMA/releases/download/v1.2.5/MDMA-Live-Visual-1.2.5.html) locally if needed. Run the same hash command with the corresponding HTML filename. Check each file before opening it.

```text
d22191a867da18de91d121c27ea7279599f6e7b3ed27906be18553cdc76ed643  MDMA-City-Designer-1.2.5.html
f7552b59fe4de64df1406b275dc6d7c6979e0231f60bf9e1210880e72ea7e6ae  MDMA-Live-Visual-1.2.5.html
```

## Install over USB

1. Stop playback, wait for any save to finish and connect the FM-1 with a USB data cable. Open the [FM-1 Firmware Hub](https://thefirmwarehub.com/firmware/mdma).
2. Choose the verified local `mdma-1.2.5.fwsc`. Confirm the FM-1 target and updater ID `FM-1_63770001`. Older releases can share this ID, so verify the filename and checksum too.
3. Keep power and USB connected through completion. Check the USB name `MDMA FM-1` after restart. Check your cities before saving changes.

A key press or encoder turn skips the startup animation. Follow the [device checklist](hardware.md) after installation.

## Recovery

For an earlier MDMA version, use the firmware, checksum, City Designer and instructions from the same release. Keep any new export separate. Restore the original version-compatible JSON only after checking [step memory and migration](production.md#step-memory-and-migration). A main restore replaces the main set and leaves CITY BACKUP separate. For older MGR6 targets, follow the [two-restore procedure](production.md#city-cycles) before downgrading. Stop if verification fails and preserve readable data.

- [1.2.0 release](https://github.com/mdmarinato/MDMA/releases/tag/v1.2.0) · [Firmware](https://github.com/mdmarinato/MDMA/releases/download/v1.2.0/mdma-1.2.0.fwsc) · [SHA-256](https://github.com/mdmarinato/MDMA/releases/download/v1.2.0/SHA256SUMS)
- [1.0.0 release](https://github.com/mdmarinato/MDMA/releases/tag/v1.0.0) · [Installation guide](https://github.com/mdmarinato/MDMA/blob/v1.0.0/docs/install.md)
- [0.9.9 Beta](https://github.com/mdmarinato/MDMA/releases/tag/v0.9.9) · [Firmware](https://github.com/mdmarinato/MDMA/releases/download/v0.9.9/mdma-0.9.9.fwsc) · [SHA-256](https://github.com/mdmarinato/MDMA/releases/download/v0.9.9/SHA256SUMS)
- [0.8.5 archive](https://github.com/mdmarinato/MDMA/releases/tag/v0.8.5) · [Firmware](https://github.com/mdmarinato/MDMA/releases/download/v0.8.5/mdma-0.8.5.fwsc) · [SHA-256](https://github.com/mdmarinato/MDMA/releases/download/v0.8.5/SHA256SUMS)
- [0.5.7 archive](../downloads/v0.5.7/README.md) · [Controls](https://github.com/mdmarinato/MDMA/blob/v0.5.7/docs/controls.md)

The [1.2.3 archive](../downloads/v1.2.3/README.md) is a historical Git mirror. Its GitHub Release was removed; use the published 1.2.0 release for a near-version rollback if your backup is compatible.

Dinghy documents a USB rescue mode. Hold **OCT−** while turning on the FM-1 to enter it. Then select the official M-VAVE firmware package for your device in the updater. Returning to stock V16 and compatibility with stock V15 and V16 still need to be checked on a physical FM-1. [Dinghy recovery reference](https://github.com/zvenson/dinghy/tree/ea1b6bf5973b11f9b4b806d08155602aaa0b505e)

## Archived test MDMA 0.9.6

[Download the test firmware](https://raw.githubusercontent.com/mdmarinato/MDMA/62b3aec1608df891f9dd2e9c142e5fec4f1f2284/downloads/v0.9.6/mdma-0.9.6.fwsc) · [Save the matching editor as backup.html](https://raw.githubusercontent.com/mdmarinato/MDMA/62b3aec1608df891f9dd2e9c142e5fec4f1f2284/docs/backup.html) · [Test notes](../downloads/v0.9.6/README.md)

Back up your cities and keep the original JSON. Use the FM-1 updater's local file picker and verify `FM-1_63770001`. Start with MASTER low. Select the downloaded file explicitly, since the catalog can offer the stable version. Compare SHA-256 with the two values below. The test [checksum file](../downloads/v0.9.6/SHA256SUMS) uses a path relative to the repository root.

```text
ecaa6ef13ac8a30b6bee732f5a35057b11112d40c9c9f7741a9b049195121531  mdma-0.9.6.fwsc
e1b55ea4e83e6e8497cc0db83047c2beabab35c6b5a607b40cbf171c652f018d  backup.html
```
