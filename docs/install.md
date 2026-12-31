# Install MDMA 1.3.0 on the M-VAVE FM-1

[1.3.0 release](https://github.com/mdmarinato/MDMA/releases/tag/v1.3.0) · [HTML updater](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/mdma-1.3.0.html) · [Python updater](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/mdma-1.3.0.py) · [SHA-256](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/SHA256SUMS)

**[Back up your cities](backup.md) before updating.** Keep the original JSON and a verified copy of your previous firmware. Record SAMPLE and VOCAL performances separately. USB project backups exclude session audio, modulation and the separate CITY BACKUP slot. A factory reset is unnecessary. If upgrading from 0.6.2, read the [reset warning](backup.md#reset-warning-for-062).

The newly numbered package has not been tested on physical FM-1 hardware. The earlier operator smoke report applies only to 1.2.6-rc1. The [qualification report](qualification.md) separates software checks from physical FM-1 checks. Use a spare set and keep MASTER low. PLAY can start the drums with an empty SAMPLE selected.

## Verify the download

**Already have `mdma-1.3.0.fwsc`?** Verify its size (612,252 bytes) and SHA-256 against the [stock manifest](../firmware/release.sha256). If both match, go directly to [Install over USB](#install-over-usb). The complete file works without the incremental tools or an installed 1.2.9 version.

If you have only the incremental release files, prepare the complete image on your computer first.

1. Keep an authorized copy of the [1.2.9 base file](https://github.com/mdmarinato/MDMA/releases/download/v1.2.9/mdma-1.2.9.fwsc). You only need the file. Leave the device disconnected while preparing the update.
2. Check your chosen updater against [the published manifest](../downloads/v1.3.0/SHA256SUMS-RELEASE.txt). Download the HTML file and open it locally in a current browser. Select the base file and save the verified result. Alternatively run `python3 mdma-1.3.0.py mdma-1.2.9.fwsc` in the download directory.
3. Check both hashes below. The release manifest covers downloads. The [build manifest](../firmware/release.sha256) covers the locally generated output. Stop on any mismatch.

```text
fe5bd26058ab56d20993802d49152d4d7a090124a910f16f6cda59e982649b0d  mdma-1.2.9.fwsc
a404cb7c10bce4fee64705c964ec359c70f1f539e923322436f546022974c141  mdma-1.3.0.fwsc
```

- Windows PowerShell — `Get-FileHash .\mdma-1.3.0.fwsc -Algorithm SHA256`
- macOS — `shasum -a 256 mdma-1.3.0.fwsc`
- Linux — `sha256sum mdma-1.3.0.fwsc`

## Verify City Designer

Extract the [performance cockpit ZIP](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/MDMA-Performance-1.3.0.zip). Open `MDMA-1.3.0/docs/performance-cockpit.html`. City Designer and Live Visual are also available as `backup.html` and `live.html` in the same folder. The [Hub shortcuts](stations.md#tools-in-the-hub) point to 1.2.8 copies of the same two standalone pages. The ZIP also contains the unified cockpit. Its bundled manuals reflect the original source snapshot. Use this page for 1.3.0 installation and rollback.

## Install over USB

1. Stop playback, wait for any save to finish and connect the FM-1 with a USB data cable. Open the [FM-1 Firmware Hub](https://thefirmwarehub.com/firmware/mdma).
2. Choose the verified local `mdma-1.3.0.fwsc`. Confirm the FM-1 target and updater ID `FM-1_63770001`. Older releases can share this ID, so verify the filename and checksum too.
3. Keep power and USB connected through completion. Check the USB name `MDMA FM-1` after restart. Check your cities before saving changes.

A key press or encoder turn skips the startup animation. Follow the [device checklist](hardware.md) after installation.

## Recovery

To roll back, reinstall the verified [1.2.9 package and companions](../downloads/v1.2.9/README.md). Keep a separate copy of any newer projects.

For an earlier MDMA version, use the firmware, checksum, City Designer and instructions from the same release. Keep any new export separate. Restore the original version-compatible JSON only after checking [step memory and migration](production.md#step-memory-and-migration). A main restore replaces the main set and leaves CITY BACKUP separate. For older MGR6 targets, follow the [two-restore procedure](production.md#city-cycles) before downgrading. Stop if verification fails and preserve readable data.

- [1.2.5 firmware and companions](https://github.com/mdmarinato/MDMA/releases/tag/v1.2.5) · [Checksum and notes](../downloads/v1.2.5/README.md)
- [1.2.0 archived firmware and companions](../downloads/v1.2.0/README.md) · [Source tag](https://github.com/mdmarinato/MDMA/tree/v1.2.0)
- [1.0.0 archived firmware and companions](../downloads/v1.0.0/README.md) · [Source tag](https://github.com/mdmarinato/MDMA/tree/v1.0.0)
- [0.9.9 Beta source tag](https://github.com/mdmarinato/MDMA/tree/v0.9.9) · [Recorded firmware digest](https://raw.githubusercontent.com/mdmarinato/MDMA/631b4bc4e947cc3ea88745d1c241439ee144cd0a/firmware/preview.sha256). The Release firmware asset was removed; the tagged source does not contain matching firmware bytes.
- [0.8.5 archived firmware and City Designer](../downloads/v0.8.5/README.md) · [Source tag](https://github.com/mdmarinato/MDMA/tree/v0.8.5)
- [0.5.7 archive](../downloads/v0.5.7/README.md) · [Controls](https://github.com/mdmarinato/MDMA/blob/v0.5.7/docs/controls.md)

The [1.2.3 archive](../downloads/v1.2.3/README.md) is a historical Git mirror. Its GitHub Release was removed; use the verified 1.2.0 Git archive for a near-version rollback if your backup is compatible.

Dinghy documents a USB rescue mode. Hold **OCT−** while turning on the FM-1 to enter it. Then select the official M-VAVE firmware package for your device in the updater. Returning to stock V16 and compatibility with stock V15 and V16 still need to be checked on a physical FM-1. [Dinghy recovery reference](https://github.com/zvenson/dinghy/tree/ea1b6bf5973b11f9b4b806d08155602aaa0b505e)

## Archived test MDMA 0.9.6

[Download the test firmware](https://raw.githubusercontent.com/mdmarinato/MDMA/62b3aec1608df891f9dd2e9c142e5fec4f1f2284/downloads/v0.9.6/mdma-0.9.6.fwsc) · [Save the matching editor as backup.html](https://raw.githubusercontent.com/mdmarinato/MDMA/62b3aec1608df891f9dd2e9c142e5fec4f1f2284/docs/backup.html) · [Test notes](../downloads/v0.9.6/README.md)

Back up your cities and keep the original JSON. Use the FM-1 updater's local file picker and verify `FM-1_63770001`. Start with MASTER low. Select the downloaded file explicitly, since the catalog can offer the stable version. Compare SHA-256 with the two values below. The test [checksum file](../downloads/v0.9.6/SHA256SUMS) uses a path relative to the repository root.

```text
ecaa6ef13ac8a30b6bee732f5a35057b11112d40c9c9f7741a9b049195121531  mdma-0.9.6.fwsc
e1b55ea4e83e6e8497cc0db83047c2beabab35c6b5a607b40cbf171c652f018d  backup.html
```
