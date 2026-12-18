# MDMA · FM-1 hardware checklist

[Studio, project mode and export](production.md) · [Software report](qualification.md)

## 0.8.5-rc4 trial

Use the [current test package](../downloads/v0.8.5-rc4/README.md) and verify its digest. Keep an offline backup. Test both skins on a disposable set. Hardware confirmation is pending for this build.

1. [Play and mix](controls.md#play-shape-and-mix) through four bars on Peak. Hold a white key while switching banks. Check that EDIT returns the previous bank and that releasing the key stops the note. Check all four bars at minimum, center and maximum. Compare with Classic.
2. [Record a pattern](controls.md#record-into-the-pattern). Discard one take, keep another and undo it in SEQ. Try multiple drum lanes and two bass notes on the same step. Compare the heard octave with playback. Check full memory, a queued city and a canceled preview.
3. Run the save, rollback, 30-minute playback and pattern transfer checks below on this build. Record version, clock, headroom and late blocks before and after playing.

## 0.8.5-rc3 trial

The player reported successful playback and good sound on the FM-1. The remaining checks also apply to the current build.

For the [previous build](../downloads/v0.8.5-rc3/README.md) or the current build, repeat these checks in Prisma and Classic.

1. On blank storage, confirm PROJECT and the free record count. With a known MGR6 set, confirm paused autosave. Stop, release all keys and compare **Back up last save** with the original. Edit one note and check that only **Download current setup** includes it. Reboot after all writes are idle and verify the original loads.
2. On a copy, confirm **MAIN SAVE → ALL CITIES**, wait for verification and reboot. Verify the project, remaining slots, City cycles and a separate CITY BACKUP. Check the [rollback procedure](production.md#city-cycles) separately.
3. Play all six layers for 30 minutes. Reset the SYSTEM audio test with SEL. Record clock, maximum block time, late blocks and guard level before and after the trial. Hold EDIT, sweep each knob, release on a downbeat and check the mix returns. Try STOP during the gesture.
4. Transfer a drum variation, then a melody with rests and ties. Check REC and SEL for undo and redo. Fill the remaining capacity, try an oversized paste and verify the old pattern still plays unchanged. Check the first key, MAP labels and Levels after changing city.

## 0.8.5-rc2 trial

Use the [candidate package and checksum](../downloads/v0.8.5-rc2/README.md). Keep the original JSON offline. On MGR6, play all six layers for 30 minutes. Try CITY 8 on Lead and CITY 16 on Bass, then change tempo, scenes, room type and cities. Record the clock, peak block time, late counter before and after playback, guard level, and any unexpected sound. Check both skins and the first key after boot. Allow at least eight seconds of low processing load before checking recovery.

| Check | Expected on 0.8.5-rc2 |
| --- | --- |
| GLO → SYSTEM | Check 0.8.5-rc2 and the flash ID. Run the [audio test](../downloads/v0.8.5-rc2/README.md#audio-test). Press SEL once at the start. Turn SELECT to verify the lifetime late count. |
| [MAP and Levels](../downloads/v0.8.5-rc2/README.md#map-and-levels) | SEL changes only the view. Short and long REC gestures open different tools. Check both skins. |
| ARP with every layer off | Hold a white key with the internal clock. Sound starts and ends with the key. OCT− and OCT+ change layer. |
| SEQ on drums | Black key 11 mutes all lanes from an unmuted state. Press again to clear all mutes. |
| SAVE with a disposable set | A single-city save pauses autosave. Resetting all cities clears that pause. A pending project conversion still requires ALL CITIES. |

Test power cycling, USB restore and the [downgrade path](production.md#city-cycles) separately with a disposable copy of the set. Preserve the original CITY BACKUP. For the trial, skip the 0.8.2 installation section and continue with [both skins](#try-both-skins).

## Before installing 0.8.2

1. Export the original cities with [City Designer](backup.md). Keep your JSON and previous firmware file. The separate CITY BACKUP and session-only settings are outside this export.
2. Check `mdma-0.8.2.fwsc` against [the package SHA-256](../firmware/release.sha256). In PowerShell, run `Get-FileHash .\mdma-0.8.2.fwsc -Algorithm SHA256`. Stop if the hash differs.
3. Follow the [USB installation guide](install.md#install-over-usb). Open GLO, select SYSTEM and press OCT+ to confirm version 0.8.2. Record the flash ID and LATE BLOCKS. Press GLO to return.

## Try both skins

Start with the master volume low. Use HOME to return to LIST, the six-layer view with the selected scene highlighted. Hold REC in LIST for 600 ms or use GLO → SKIN to switch skins. A quick tap in LIST during playback starts a take. Tap again to cancel. Repeat the same gestures in each skin.

| Check | Expected behavior |
| --- | --- |
| Startup | Check the silent 1.2-second animation. Press GLO during startup and confirm that it opens immediately. Hold HOME during a separate boot to enter diagnostics. |
| LIST, MAP, MIXER | HOME cycles through the three views. PLAY/STOP from silence starts drums and bass. The triangle beside BPM indicates playback. Switching skins keeps the groove and the selected layer. |
| Pending city | During playback turn PRESETS. Visit MAP and MIXER. NEXT must show the destination until the next bar. Reverse the turn before the bar to cancel. |
| GLOBAL | Check all twelve settings in both directions. Verify the scroll indicator, legibility and separation between the last row and footer. |
| Scene keys | Start playback. Tap black keys 2, 4, 3 and 1 in one bar. The filled label and LED should follow each press immediately. End on a different scene and listen for the switch at the next bar. |
| EDIT | Tap to edit the sound. Turn each knob and watch the corresponding value and bar. Hold EDIT for half a second on any normal page to see the current controls. Release to return. |
| REC tools | In EDIT press REC. Pick slot 3 with SELECT. Use OCT−/+ through all six layers in ROUTES, tap REC and repeat in ENVELOPE. Verify the slot on return and check the BPM. Hold REC, turn SELECT to SCOPE and release. Open SYSTEM separately from GLO with OCT+. |
| Colors | Compare the three cities, then a generated city in a spare slot. Change CITY COLOR in one city. Check the other cities, switch skins and return to DEFAULT. A restart restores Prisma and automatic colors. |
| ARP | Hold a chord. The strip shows held keys and the sounding step. Release the keys, then try the last black key for DIRECT. |
| SEQ | Toggle a hit. Hold a step to adjust it. Release it and press REC to undo. With the step released, knob 4 and OCT−/+ select another layer. A dash means AUTO. |
| MIXER | Check that only the selected MIX card shows VOLUME. Listen for clicks or dropouts while changing banks, moving between pages and switching skins. Check the late block counter in SYSTEM. |
| SAVE and GLOBAL | Review the target with OCT+ and cancel with OCT−. Holding EDIT must leave the confirmation visible. Avoid destructive changes during review. |

**Storage reminder.** Saving CURRENT CITY pauses autosave. On RC2 the SAVE page shows SAVE ALL TO RESUME AUTOSAVE. Save ALL CITIES to resume after reviewing the other cities. Wait for CITY SAVED or SAVED AND VERIFIED before switching off.

## Sustained audio

Start with the master low. Play all six layers for 30 minutes. Cycle through the scenes, trigger rolls, move the FX controls and view Scope. Compare with your previous build at matched volume. Check for harsh attacks, dropouts, clicks, unstable pitch and missing notes. Return to GLO → SYSTEM. Require zero new late blocks and a maximum below 5,803 µs. Verify USB and TRS sync separately.

**Report back.** Include the firmware version, city, skin, controls, elapsed time and anything unusual you heard or saw. A photo of both SYSTEM views helps distinguish a new late block from an older one.

| Version | City / scene | Layers | Duration | Lowest headroom | Late blocks | Audio mode | Notes |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 0.8.5-rc2 | | | | | | | |

## Additional device tests

Record device revision, previous firmware, package digest, host OS and result for each test. Keep city backups private.

| Order | Test | Evidence to collect |
| --- | --- | --- |
| 1 | Backup and recovery | Export cities. On a test unit verify rescue mode and a return to the exact stock revision. |
| 2 | Installation and upgrades | Test a first installation and upgrades from 0.5.7 and 0.6.2. Confirm USB name, updater ID, cities and CITY BACKUP after power cycling. |
| 3 | Storage and safe boot | Test HOME startup and write protection on each supported flash revision. Restore JSON, save one city and check the others after 33 seconds of silence and restart. Repeat the generated-city reset on disposable data. |
| 4 | Live performance | Switch skins, use arbitrary drum subsets, takes, rolls and scene changes. Check legibility, peak audio time, stack use and display transfer time. |
| 5 | MIDI and audio | Check USB and TRS clock, CC learn and timing under load. Compare level-matched analog recordings with 0.5.7 for clicks, lost steps, cymbal brightness, room tails, EQ and phaser changes. |
