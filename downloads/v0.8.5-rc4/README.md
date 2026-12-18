# MDMA 0.8.5-rc4 for M-VAVE FM-1

**Test build in development.** The [public release](../v0.8.2/README.md) is 0.8.2. Physical FM-1 checks remain open.

[Download mdma-0.8.5-rc4.fwsc](https://raw.githubusercontent.com/mdmarinato/MDMA/ecc134736c9ea4f50bdc65795b9457ad63b715bd/downloads/v0.8.5-rc4/mdma-0.8.5-rc4.fwsc) · [SHA-256](https://raw.githubusercontent.com/mdmarinato/MDMA/ecc134736c9ea4f50bdc65795b9457ad63b715bd/downloads/v0.8.5-rc4/SHA256SUMS) · [Save City Designer as HTML](https://raw.githubusercontent.com/mdmarinato/MDMA/ecc134736c9ea4f50bdc65795b9457ad63b715bd/docs/backup.html) · [Software results](../../docs/qualification.md)

## Before installing

1. [Export your cities](../../docs/backup.md#transfer-over-usb) with the editor that matches your current firmware. Reopen the JSON. Keep the original offline along with your previous firmware. A main export excludes CITY BACKUP.
2. Verify the 612,218-byte package against the digest below. Use `Get-FileHash .\mdma-0.8.5-rc4.fwsc -Algorithm SHA256` on Windows or `sha256sum mdma-0.8.5-rc4.fwsc` on Linux.
3. In the [FM-1 Firmware Hub](https://thefirmwarehub.com/firmware/mdma), choose the downloaded file. Check the target `FM-1_63900001`. Stop if the target differs. Keep power connected throughout the update.
4. Start at low volume. Open **GLO → SYSTEM → OCT+** and check the version, flash status and original set. If writes are protected, export the readable set and stop.

```text
9478a427a53531656884e16516b4254668036d7a0329bdc2acda4ecb5f867748
```

## Play the new build

Both skins run in the same image. Hold REC in LIST to switch. Start with the [unified control guide](../../docs/controls.md) and try these three checks.

1. Play a chord in ARP. Choose Peak with the fourth black key. Stay there for four bars, then choose Groove. A scene should change only when you choose it.
2. In MIXER, hold a white key. Tap EDIT to change the timbre while watching the six meters. Tap again to resume mixing. Sweep the four knobs with EDIT held and release. Your earlier sound should return.
3. In LIST during playback, tap REC, play a short pattern and tap REC again to discard it. Try again with SEL to keep the pattern. Open SEQ and press REC to undo. A take adds notes or drum hits to one variation of 16 steps.

[Physical test checklist](../../docs/hardware.md#085-rc4-trial) · [Screens](../../docs/screens.md#development-controls--085-rc4)

## Save and rollback

New sets use MGR7. An MGR6 save opens in memory with autosave paused. Stop playback, release all keys and use **Back up last save** in the matching editor to export the committed set. **Download current setup** includes unsaved edits. Compare the files before confirming **MAIN SAVE → ALL CITIES**. That confirmation converts the main save.

To go back, keep a separate copy of any new work. Follow the [two-restore procedure](../../docs/production.md#city-cycles) before reinstalling 0.8.2. Leave CITY BACKUP untouched if you need to preserve it.
