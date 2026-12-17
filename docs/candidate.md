# MDMA 0.8.0-rc1 for M-VAVE FM-1

**Test build awaiting hardware review.** The [public release](https://github.com/mdmarinato/MDMA/releases/tag/v0.7.7) remains 0.7.7. The [visual guide](screens.md) shows this candidate. Both skins run in one package.

## Before installing

1. Export the original cities with [City Designer](backup.md). Keep your JSON and previous firmware file. The separate POINT and session-only settings are outside this export.
2. Check `mdma-0.8.0-rc1.fwsc` against [the candidate SHA-256](../firmware/candidate.sha256). In PowerShell, run `Get-FileHash .\mdma-0.8.0-rc1.fwsc -Algorithm SHA256`. Stop if the hash differs.
3. Use the local candidate file with the [FM-1 USB updater](install.md#install-over-usb). The device ID is `FM-1_63770001`. To verify the version, tap EDIT, release it and press REC to open MATRIX. Continue pressing REC until SYSTEM shows **V0.8.0-RC1**.

## Try both skins

Start with the master volume low. Use HOME to return to LIST. Press REC in LIST to switch skins. Repeat the same gestures in each skin.

| Check | Expected behavior |
| --- | --- |
| LIST, MAP, MIXER | HOME cycles through the three views. PLAY/STOP from silence starts drums and bass. The triangle beside BPM indicates playback. Switching skins keeps the groove and the selected layer. |
| EDIT | Tap to edit the sound. Turn each knob and watch the corresponding value and bar. Hold EDIT for half a second on any normal page to see a short list. Release to return. |
| ARP | Hold a chord. The strip shows held keys and the sounding step. Release the keys, then try the last black key for DIRECT. |
| SEQ | Toggle a hit. Hold a step to adjust it. Release it and press REC to undo. K4 selects another layer. A dash means AUTO. |
| MIXER | Listen for clicks or dropouts while changing banks, moving between pages and switching skins. Check the late block counter in SYSTEM. |
| SAVE and GLOBAL | Review the target with OCT+ and cancel with OCT−. Holding EDIT must leave the confirmation visible. Avoid destructive changes during review. |

**Storage reminder.** Saving CURRENT CITY pauses autosave. The SAVE page shows AUTOSAVE PAUSED. Save ALL CITIES to resume after reviewing the other cities. Wait for CITY SAVED or SAVED AND VERIFIED before switching off.

## Validation

The candidate passed `make verify`, the host suites and the timed LCD tour on both skins. The two-layer and six-layer stereo WAVs matched the corresponding 0.7.7 captures byte for byte. The emulator restored eight cities, loaded a 0.5.7 POINT and tested safe boot with writes disabled.

Across 45,497 measured blocks the emulator recorded zero late blocks, including zero during the separate editing intervals. Each 256-frame block has 5,802.67 µs. These are individual runs on FM-1 Emu with JIT and simulated LCD timing.

| Clock | Test | Blocks | Peak µs | Margin |
| ---: | --- | ---: | ---: | ---: |
| 60 MHz | Dry | 6,205 | 4,936.08 | 14.93% |
| 60 MHz | EQ | 6,204 | 4,522.38 | 22.06% |
| 60 MHz | Rolls | 1,379 | 4,281.08 | 26.22% |
| 60 MHz | Stress | 6,891 | 5,694.38 | 1.87% |
| 60 MHz | Matrix and Scope | 2,068 | 5,716.88 | 1.48% |
| 100 MHz | Dry | 6,206 | 5,150.92 | 11.23% |
| 100 MHz | EQ | 6,206 | 4,551.83 | 21.56% |
| 100 MHz | Rolls | 1,379 | 5,287.46 | 8.88% |
| 100 MHz | Stress | 6,891 | 4,325.33 | 25.46% |
| 100 MHz | Matrix and Scope | 2,068 | 4,289.25 | 26.08% |

At 60 MHz, the margin for Matrix and Scope decreased from 1.95% on 0.7.7 to 1.48% on this candidate. The stress margin increased from 1.68% to 1.87%. Both reference runs were repeated with the same emulator. See the [reference results](lab.md#emulator-results) and [reproduction steps](build.md). Use 100 MHz for interactive emulator checks.

Physical display legibility, USB installation, rollback and sustained audio performance still need an FM-1.

[Controls](controls.md) · [Skin comparison](skins.md) · [Build digest](../firmware/candidate.sha256)
