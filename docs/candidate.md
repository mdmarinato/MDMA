# MDMA 0.8.0-rc2 for M-VAVE FM-1

**[Download the pre-release](https://github.com/mdmarinato/MDMA/releases/tag/v0.8.0-rc2)** for hardware review. The [public release](https://github.com/mdmarinato/MDMA/releases/tag/v0.7.7) remains 0.7.7. The [visual guide](screens.md) shows this candidate. Both skins run in one package.

## Before installing

1. Export the original cities with [City Designer](backup.md). Keep your JSON and previous firmware file. The separate POINT and session-only settings are outside this export.
2. Check `mdma-0.8.0-rc2.fwsc` against [the candidate SHA-256](../firmware/candidate.sha256). In PowerShell, run `Get-FileHash .\mdma-0.8.0-rc2.fwsc -Algorithm SHA256`. Stop if the hash differs.
3. Use the local candidate file with the [FM-1 USB updater](install.md#install-over-usb). The device ID is `FM-1_63770001`. To verify the version, tap EDIT, release it and press REC to open MATRIX. Continue pressing REC until SYSTEM shows **V0.8.0-RC2**.

## Try both skins

Start with the master volume low. Use HOME to return to LIST. Hold REC in LIST for 600 ms or use GLO → SKIN to switch skins. A quick tap in LIST leaves the skin unchanged. Repeat the same gestures in each skin.

| Check | Expected behavior |
| --- | --- |
| LIST, MAP, MIXER | HOME cycles through the three views. PLAY/STOP from silence starts drums and bass. The triangle beside BPM indicates playback. Switching skins keeps the groove and the selected layer. |
| Scene keys | Start playback. Tap black keys 2, 4, 3 and 1 in one bar. The filled label and LED should follow each press immediately. End on a different scene and listen for the switch at the next bar. |
| EDIT | Tap to edit the sound. Turn each knob and watch the corresponding value and bar. Hold EDIT for half a second on any normal page to see the current controls. Release to return. |
| REC tools | In EDIT press REC. Pick slot 3 with SELECT. Use OCT−/+ through all six layers in MATRIX, tap REC and repeat in CONTOUR. Verify the slot on return and check the BPM. Hold REC and turn SELECT to jump to SYSTEM. |
| Colors | Compare the three cities, then a generated city in a spare slot. Change PALETTE in one city. Check the other cities, switch skins and return to AUTO. A restart restores Prisma and automatic colors. |
| ARP | Hold a chord. The strip shows held keys and the sounding step. Release the keys, then try the last black key for DIRECT. |
| SEQ | Toggle a hit. Hold a step to adjust it. Release it and press REC to undo. With the step released, K4 and OCT−/+ select another layer. A dash means AUTO. |
| MIXER | Listen for clicks or dropouts while changing banks, moving between pages and switching skins. Check the late block counter in SYSTEM. |
| SAVE and GLOBAL | Review the target with OCT+ and cancel with OCT−. Holding EDIT must leave the confirmation visible. Avoid destructive changes during review. |

**Storage reminder.** Saving CURRENT CITY pauses autosave. The SAVE page shows AUTOSAVE PAUSED. Save ALL CITIES to resume after reviewing the other cities. Wait for CITY SAVED or SAVED AND VERIFIED before switching off.

**Report back.** Record the city, skin, screen, button sequence and SYSTEM late block count before and after playback. Include the installed version and any visible clipping, missing controls or audio glitches. Keep the original JSON until you have checked a restart. The stable firmware and [recovery instructions](install.md#recovery) remain available.

## Validation

The candidate passed `make verify`, the host suites and the timed LCD tour on both skins. The two-layer and six-layer stereo WAVs matched the corresponding 0.7.7 captures byte for byte. The emulator tested the eight-city limit, restored saved edits, loaded a 0.5.7 POINT and tested safe boot with writes disabled.

Across 45,497 measured blocks the emulator recorded zero late blocks, including zero during the separate editing intervals. Each 256-frame block has 5,802.67 µs. These are individual runs on FM-1 Emu with JIT and simulated LCD timing.

| Clock | Test | Blocks | Peak µs | Margin |
| ---: | --- | ---: | ---: | ---: |
| 60 MHz | Dry | 6,205 | 4,907.83 | 15.42% |
| 60 MHz | EQ | 6,205 | 4,489.17 | 22.64% |
| 60 MHz | Rolls | 1,379 | 4,250.54 | 26.75% |
| 60 MHz | Stress | 6,891 | 5,657.71 | 2.50% |
| 60 MHz | Matrix and Scope | 2,068 | 5,645.58 | 2.71% |
| 100 MHz | Dry | 6,206 | 5,109.88 | 11.94% |
| 100 MHz | EQ | 6,206 | 4,507.54 | 22.32% |
| 100 MHz | Rolls | 1,378 | 4,975.67 | 14.25% |
| 100 MHz | Stress | 6,891 | 4,299.58 | 25.90% |
| 100 MHz | Matrix and Scope | 2,068 | 4,271.21 | 26.39% |

At 60 MHz, the margin for Matrix and Scope increased from 1.95% on 0.7.7 to 2.71% on this candidate. The stress margin increased from 1.68% to 2.50%. Both reference runs were repeated with the same emulator. See the [reference results](lab.md#emulator-results) and [reproduction steps](build.md). Use 100 MHz for interactive emulator checks.

Physical display legibility, USB installation, rollback and sustained audio performance still need an FM-1.

[Controls](controls.md) · [Skin comparison](skins.md) · [Build digest](../firmware/candidate.sha256)
