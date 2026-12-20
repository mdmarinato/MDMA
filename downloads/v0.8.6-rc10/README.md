# MDMA 0.8.6-rc10 for FM-1

[Download test firmware](https://raw.githubusercontent.com/mdmarinato/MDMA/8354192383d700a23ba570b7e5f6c7c19ff78a9c/downloads/v0.8.6-rc10/mdma-0.8.6-rc10.fwsc) · [City Designer](https://raw.githubusercontent.com/mdmarinato/MDMA/8354192383d700a23ba570b7e5f6c7c19ff78a9c/docs/backup.html) · [SHA-256](SHA256SUMS) · [Memory](memory.json)

Use a [backup](../../docs/backup.md) and a spare project. Start with MASTER low. Follow [USB installation and recovery](../../docs/install.md). Stable firmware remains 0.8.5.

## Verify before installing

Save the firmware and checksum file. From the firmware folder, run `Get-FileHash .\mdma-0.8.6-rc10.fwsc` in PowerShell or `shasum -a 256 mdma-0.8.6-rc10.fwsc` on macOS or Linux. Compare the digest with the first field of SHA256SUMS. The RC10 image is 612,252 bytes and uses package ID `FM-1_63900001`. The stable package uses a different ID.

## Check the display and Bluetooth

1. Double-tap **GLO** and open Bluetooth or USB Audio with **OCT+**. Check the **BT** and **USB** headers in Prisma and Classic. The play indicator and BPM should be separate from the title. Full labels remain in the list and status card.
2. With Wi-Fi off, press **OCT+** inside Bluetooth to go from **OFF** to **READY**. A known phone can reconnect in this session. Press **OCT+** again to open **PAIRING** for 60 seconds. Choose **FM1 BT Receiver** on the phone and check for **CONNECTED**. Use **ENV** to disable Bluetooth before using Wi-Fi.
3. Check [Reader over USB MIDI](../../docs/accessibility.md) with Chrome or Edge. Confirm speech on the computer and check that Bluetooth identifiers stay private.
4. Repeat the [RC9 Radio test](../v0.8.6-rc9/README.md#test-in-this-order) and the [hardware checklist](../../docs/hardware.md). Record the exact version and any unexpected restart. Keep pairing codes and network details private.

[Software results](../../docs/qualification.md) · [Notices](../../firmware/notices/README.md)
