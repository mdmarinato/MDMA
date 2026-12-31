# City Designer, backups and restore

[MDMA 1.3.0](https://github.com/mdmarinato/MDMA/releases/tag/v1.3.0) · [Changes](../CHANGELOG.md) · [City Designer in the cockpit ZIP](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/MDMA-Performance-1.3.0.zip) · [Verification](qualification.md)

**Public archive 0.9.6** · [Matching City Designer](https://raw.githubusercontent.com/mdmarinato/MDMA/62b3aec1608df891f9dd2e9c142e5fec4f1f2284/docs/backup.html). Project formats remain compatible with 0.8.5. Wi-Fi credentials, Global preferences, Sample and Vocal session data and FX scene overrides stay outside project exports.

[Studio, project mode and export](production.md) · [Software report](qualification.md)

**1.0.0.** City cycles use PHR3. Keep your original JSON and follow [the downgrade procedure](production.md#city-cycles) before reinstalling 0.8.2. An older readable city backup remains available when the newer copy has invalid city data. Writes to that pair remain blocked. A committed deletion still takes precedence.

**Save formats.** 1.0.0 starts new sets in MGR7. Older files keep their format in the editor. On the FM-1, opening an MGR6 save pauses autosave until you confirm MAIN SAVE → ALL CITIES. MGR6 preserves 16 shared step records. Its extra 48 slots are temporary. [MGR7 project mode](production.md#step-memory-and-migration) stores up to 64 records and the Studio and performance tool settings. Keep a separate MGR6 copy for older firmware.

City Designer is a single HTML file. It runs locally and has no dependencies. Keep a copy of your original JSON before changing any city, installing a new version or returning to an earlier release.

**Session material.** Project SAVE, CITY BACKUP and USB project exports do not
include SAMPLE audio, VOCAL phrases or their per-city ENV and LFO settings. Record audio separately before a restart. A completed take or phrase can still be
available in the current session after SAVE, but it will not return from a
project backup or survive turning the FM-1 off.

## Reset warning for 0.6.2

On the older 0.6.2 pre-release, avoid **GLO → FACTORY RESET → ALL CITIES** after editing steps in a generated city. Leftover step records can cause **SAVE VERIFY FAIL**. On restart the previous save may load and further writes may be blocked. Export a backup before making changes. If writes are blocked, preserve the original backup and report the message and firmware version. Do not erase flash.

Since 0.7.7, MDMA clears the removed cities’ step records and validates new saves before writing. It does not repair previously damaged saves.

## Edit without a device

1. Download the City Designer linked above, [verify the file](install.md#verify-city-designer) and open it in a browser. For older releases use the editor from the same release.
2. Start from the factory set or choose **Open JSON**. A set holds Búzios, Rio, Ibiza and up to five additional cities. Choose an unused recipe and click **Add city** to create one.
3. Select a city. Set BPM, root, scale, swing and scene. Choose a layer. **Sound from** borrows a source from another city. Edits stay with the active city.
4. **Drums** has six rows of 16 hits per scene and variation. **Bass, Pluck, Lead and Sparks** have 16 note selectors per variation. Auto follows the built-in phrase. Choose a pitch, Rest or Tie to override a step across scenes. Tie skips the attack. **Amb** is a continuous drone.
5. Use Sound for the four tone controls and their modes. Values range from −20 to +20 encoder steps. Mix and Effects use 0–127. EQ uses −9 to +6 dB. See [the knob map](controls.md#mix-fx-and-eq).
6. Export JSON to save the whole set including the active city. Closing the tab discards unexported changes.

### Hear a pattern before pasting

Choose **Copy pattern**, move to a destination and review the proposed changes. **Listen A/B** renders one bar of the current mix and one with the temporary paste. Click **Paste pattern** to keep the change. The arrows shift a pattern by one step. Undo and redo work locally. A paste that would exceed the record or byte budget is refused.

### Give each city a different phrase

New cities choose variations from the recipe. In Hold mode the default bass cycles through the same four scale degrees every 32 steps per degree. Try **Vary all melodies** to switch Bass, Pluck, Lead and Sparks together. This changes the active variations using the city recipe and current settings. It leaves the original notes, drums and Amb intact. You can also change a single layer’s variation. The editor shows the overrides, not a transcription of a generated performance.

![Melodic steps and sound controls](screens/designer.png)

The summary counts shared edit records across the whole set. Shapes, rules, parameter locks and groups of melodic steps use the same pool of 16 or 64 slots. Toggling a drum hit changes the pattern mask without using a slot. The editor rejects duplicate and out-of-range step records even if the checksum matches.

## Transfer over USB

Physical restore on 1.0.0 still needs a device test. Start with a disposable copy. Keep your original JSON and verify it opens before writing. Stop playback and release keys before transfer.

Connect the FM-1. Use a browser with Web MIDI support, click **Connect MIDI**, grant SysEx access and choose the FM-1 for input and output. If a selected port disconnects, transfers are disabled until you select the port again. The editor does not switch to another MIDI device automatically.

- **Download current setup** reads the live set, including unsaved edits. During conversion this is the in-memory project.
- **Back up last save** requires a readable 4,072-byte main save and silence. It reads the saved bytes without incorporating live changes. Use this before **Save All** to keep a legacy MGR6 file. If unavailable it reports an error. Use **Open JSON** to verify your file. A legacy file retains MGR6 until you explicitly upgrade the tab.
- **Restore this set to FM-1** sends the set currently shown. Stop playback, confirm the list of cities and wait for completion. A restore replaces the main save and removes any cities absent from the set. The separate CITY BACKUP is kept.
- If the cable disconnects or verification fails, keep your backup. Check the device state before retrying. The firmware acknowledges success after reading the committed data back from flash.

This editor uses native 4,072-byte MGR6 and MGR7 backups. Older firmware can reject new melodic steps, rules and locks. Use your original backup for a downgrade.

[Performance controls](performance.md) · [Security and privacy](../.github/SECURITY.md) · [Documentation](README.md)

MDMA by [mdmarinato](https://github.com/mdmarinato)
