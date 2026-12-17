# MDMA 0.9.1-rc1 for M-VAVE FM-1

**Device test only.** [0.8.2 remains the official release](../v0.8.2/README.md). This package has not been qualified on a physical FM-1.

[Firmware](mdma-0.9.1-rc1.fwsc) · [SHA-256](SHA256SUMS) · [Save City Designer as HTML](https://raw.githubusercontent.com/mdmarinato/MDMA/a5d3007712dba3d35ed37179bb0c10391eeb287b/docs/backup.html) · [Software tests](../../docs/qualification.md)

## Before installation

1. Export your current set with the [backup procedure](../../docs/backup.md#transfer-over-usb) and reopen it. Keep that JSON, a separate MGR6 backup and the 0.8.2 firmware. The main JSON excludes CITY BACKUP.
2. Verify the SHA-256. Select the local file in the [FM-1 Firmware Hub](https://thefirmwarehub.com/firmware/mdma). This build identifies as `FM-1_63900001`. Stop on any target mismatch and keep power connected.
3. Start with the volume low. Check the version, flash status and original set. If writes are blocked, export the readable set before further testing.

## First listening test

Stay in MGR6. Open EDIT, hold REC and turn SELECT to Studio. On banks 13 and 14 turn knob 1 to CITY 8. Play all six layers and change scenes with the first four black keys. Try the [listening checklist](../../docs/production.md#city-cycles) and [device checks](../../docs/hardware.md). Record any new late blocks, playback glitches, missing edits or text that overlaps on either skin.

**Before returning to 0.8.2**, follow [the rollback steps](../../docs/production.md#city-cycles). Leave separate city backups untouched during the trial.
