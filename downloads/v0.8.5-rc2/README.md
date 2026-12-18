# MDMA 0.8.5-rc2 for M-VAVE FM-1

**Device test only.** [0.8.2 remains the official release](../v0.8.2/README.md). This package has not been qualified on a physical FM-1.

[Download mdma-0.8.5-rc2.fwsc](https://raw.githubusercontent.com/mdmarinato/MDMA/6f924e315a16a6f9243b2e3ace0884624400a69c/downloads/v0.8.5-rc2/mdma-0.8.5-rc2.fwsc) · [SHA-256](SHA256SUMS) · [Save City Designer as HTML](https://raw.githubusercontent.com/mdmarinato/MDMA/6f924e315a16a6f9243b2e3ace0884624400a69c/docs/backup.html) · [Software tests](../../docs/qualification.md)

## Before installation

1. Export your current set with the [backup procedure](../../docs/backup.md#transfer-over-usb) and reopen it. Keep that JSON, a separate MGR6 backup and the 0.8.2 firmware. The main JSON excludes CITY BACKUP.
2. Compare the checksum above with `Get-FileHash .\mdma-0.8.5-rc2.fwsc -Algorithm SHA256` in PowerShell. Select the local file in the [FM-1 Firmware Hub](https://thefirmwarehub.com/firmware/mdma). This build identifies as `FM-1_63900001`. Stop on any target mismatch and keep power connected.
3. Start with the volume low. Check the version, flash status and original set. If writes are blocked, export the readable set before further testing.

## Audio test

| Skin | GLO → SYSTEM → OCT+ | Turn SELECT | Press SAVE |
| --- | --- | --- | --- |
| Prisma | ![Audio meter](../../docs/screens/rc085-prisma-audio.png) | ![Device details](../../docs/screens/rc085-prisma-details.png) | ![Save mode](../../docs/screens/rc085-prisma-save.png) |
| Classic | ![Audio meter](../../docs/screens/rc085-classic-audio.png) | ![Device details](../../docs/screens/rc085-classic-details.png) | ![Save mode](../../docs/screens/rc085-classic-save.png) |

1. Open **GLO**, turn **SELECT** to **SYSTEM** and press **OCT+**. Check the version and flash ID. Press the **SEL button** once to start a measurement. The counters continue while you play on other pages.
2. Go to LIST with HOME. Turn on all six layers, try each drum scene, use effects and change cities. Return to SYSTEM and record the lowest **AUDIO HEADROOM**, **LATE BLOCKS** and the processing mode. Aim for zero late blocks. Avoid opening the mixer calibration page during the test because it resets the meters.
3. Turn the **SELECT knob** for the peak time, lifetime late count, memory, MIDI timing and save format. Press GLO to return. [How to read the meters](../../docs/lab.md#scope-and-diagnostics)

## MAP and Levels

| Skin | Hold REC on MAP | Release REC | Levels |
| --- | --- | --- | --- |
| Prisma | ![Motion controls](../../docs/screens/rc085-prisma-motion.png) | ![Assigned axes](../../docs/screens/rc085-prisma-motion-map.png) | ![Audible bar and step](../../docs/screens/rc085-prisma-levels.png) |
| Classic | ![Motion controls](../../docs/screens/rc085-classic-motion.png) | ![Assigned axes](../../docs/screens/rc085-classic-motion-map.png) | ![Audible bar and step](../../docs/screens/rc085-classic-levels.png) |

1. In LIST, press HOME for MAP. Press SEL to show manual positions while the sound continues. Press it again to watch motion.
2. Hold REC for 350 ms. Turn knob 1 to choose a path. Set X with SELECT and Y with ALGORITHM. Knobs 2–4 set cycles per eight beats, size and reverb. Release REC to return. A short tap opens Scope.
3. In EDIT, hold REC and turn SELECT to Levels. Watch the step marker through the end of the bar. A layer can reach full scale before the master limiter engages.

## First listening test

Stay in MGR6. Open EDIT, hold REC and turn SELECT to Studio. On banks 13 and 14 turn knob 1 to CITY 8. Return to LIST. Play all six layers and change drum scenes with black keys 1–4. In ARP those keys build a chain. Try the [listening checklist](../../docs/production.md#city-cycles) and [device checks](../../docs/hardware.md). Record any new late blocks, playback glitches, missing edits or text that overlaps on either skin.

## Saves and rollback

| SYSTEM mode | Saved by MAIN SAVE → ALL CITIES |
| --- | --- |
| CITIES (MGR6, default) | Cities, mix, patterns and 16 shared step edits. Knob 1 can add 48 temporary slots. |
| PROJECT (MGR7, optional) | Up to 64 edits plus Studio, routes, envelopes, tuning and mute groups. Turn knob 2 clockwise on the audio page, then review and confirm ALL CITIES. |

**Stay in CITIES for a reversible trial.** City cycles and custom motion are temporary in this mode. For ordinary edits use MAIN SAVE → ALL CITIES. Saving CURRENT CITY alone pauses autosave to protect changes in the other cities. CITY BACKUP is independent.

**Saving City cycles in MGR7 writes PHR3.** Only save all cities after making a backup. Firmware 0.8.2 and its editor cannot open PHR3.

**Before returning to 0.8.2**, follow [the rollback steps](../../docs/production.md#city-cycles). Leave separate city backups untouched during the trial.
