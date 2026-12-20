# MDMA 0.8.6-rc11 for FM-1

[Download test firmware](https://raw.githubusercontent.com/mdmarinato/MDMA/55f167026248eafcb087551e0bb43d443c665480/downloads/v0.8.6-rc11/mdma-0.8.6-rc11.fwsc) · [City Designer](https://raw.githubusercontent.com/mdmarinato/MDMA/55f167026248eafcb087551e0bb43d443c665480/docs/backup.html) · [SHA-256](SHA256SUMS) · [Memory](memory.json)

Use a [backup](../../docs/backup.md) and a spare project. Start with MASTER low. Follow [USB installation and recovery](../../docs/install.md). Stable firmware remains 0.8.5.

## Verify before installing

Save the firmware and checksum file. From the firmware folder, run `Get-FileHash .\mdma-0.8.6-rc11.fwsc` in PowerShell or `shasum -a 256 mdma-0.8.6-rc11.fwsc` on macOS or Linux. Compare the digest with the first field of SHA256SUMS. The RC11 image is 612,252 bytes and uses package ID `FM-1_63900001`. The stable package uses a different ID.

## Check the display

1. From LIST press **EDIT + ENV**. Check **ENV** at the top left. Hold REC to check the full **ENVELOPE** name in the tool list.
2. Return home and double-tap **GLO**. Check **ADV** above the list. The Global menu still says **ADVANCED**.
3. Repeat in Prisma and Classic. Check the play indicator, BPM and [Reader announcements](../../docs/accessibility.md). Reader should speak both full names.
4. Repeat the [Bluetooth and Radio checks](../v0.8.6-rc10/README.md#check-the-display-and-bluetooth) before using the candidate on stage.

[Hardware checklist](../../docs/hardware.md) · [Software results](../../docs/qualification.md) · [Notices](../../firmware/notices/README.md)
