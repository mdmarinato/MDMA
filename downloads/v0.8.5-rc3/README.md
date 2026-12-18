# MDMA 0.8.5-rc3 for M-VAVE FM-1

**Test build in development.** The [public release](../v0.8.2/README.md) is 0.8.2. Physical FM-1 checks remain open.

[Download mdma-0.8.5-rc3.fwsc](https://raw.githubusercontent.com/mdmarinato/MDMA/9f73799a4dc35c316c46c6a74f46f07ca197e2e2/downloads/v0.8.5-rc3/mdma-0.8.5-rc3.fwsc) · [SHA-256](https://raw.githubusercontent.com/mdmarinato/MDMA/9f73799a4dc35c316c46c6a74f46f07ca197e2e2/downloads/v0.8.5-rc3/SHA256SUMS) · [Save City Designer as HTML](https://raw.githubusercontent.com/mdmarinato/MDMA/9f73799a4dc35c316c46c6a74f46f07ca197e2e2/docs/backup.html) · [Software results](../../docs/qualification.md)

## Before installing

1. [Export your cities](../../docs/backup.md#transfer-over-usb) with the editor that matches your current firmware. Reopen the JSON. Keep the original offline along with your previous firmware. A main export excludes CITY BACKUP.
2. Verify the 612,218-byte package against the digest below. Use `Get-FileHash .\mdma-0.8.5-rc3.fwsc -Algorithm SHA256` on Windows or `sha256sum mdma-0.8.5-rc3.fwsc` on Linux.
3. In the [FM-1 Firmware Hub](https://thefirmwarehub.com/firmware/mdma), choose the downloaded file. Check the target `FM-1_63900001`. Stop if the target differs. Keep power connected throughout the update.
4. Start at low volume. Open **GLO → SYSTEM → OCT+** and check the version, flash status and original set. If writes are protected, export the readable set and stop.

```text
bba2937ba9ca839b769b8163656953f1da959b5815336a6f674cb278212acbdf
```

## First five minutes

![Prisma and Classic temporary controls and MAP labels](../../docs/screens/rc3-live-controls.png)

- **Play.** Press PLAY on LIST. Hold EDIT and turn knobs 1–4 for Tone, Echo, Space and Drive. Release EDIT on the next downbeat. Check that the previous controls return in LIST, MAP and MIXER.
- **Move a groove.** In SEQ hold SEQ and press OCT−. Pick a different variation. Hold SEQ and press OCT+. Use REC to undo and SEL to redo. Repeat with a melody.
- **Check timing.** Press SEL in SYSTEM before playing. Test all six layers and change scenes, tempo and effects. Return to SYSTEM and note the headroom, late count and processing mode. [Full hardware checklist](../../docs/hardware.md#085-rc3-trial)

## Save and rollback

New sets use MGR7. An MGR6 save opens in memory with autosave paused. Stop playback, release all keys and use **Back up last save** in the RC3 editor to export the committed set. **Download current setup** includes unsaved edits. Compare the files before confirming **MAIN SAVE → ALL CITIES**. That confirmation converts the main save.

To go back, keep a separate copy of any new work. Follow the [two-restore procedure](../../docs/production.md#city-cycles) before reinstalling 0.8.2. Leave CITY BACKUP untouched if you need to preserve it.
