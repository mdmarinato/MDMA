# City Designer, backups and restore

**0.7.0 emulator sessions.** MGR6 preserves 16 step records. The optional 48 extra records, matrix, contours, tuning, mute groups and undo stay in RAM. Neither JSON nor POINT can recover them. [Session limits](lab.md#live-edits)

City Designer is a single HTML file. It runs locally and has no dependencies. Keep a copy of your original JSON before changing any city, installing a new version or returning to an earlier release.

## Reset warning for 0.6.2

On the public 0.6.2 pre-release, avoid **GLO → FACTORY RESET → ALL CITIES** after editing steps in a generated city. Leftover step records can cause **SAVE VERIFY FAIL**. On restart the previous save may load and further writes may be blocked. Export a backup before making changes. If writes are blocked, preserve the original backup and report the message and firmware version. Do not erase flash.

The 0.7.0 emulator build clears the removed cities’ step records and validates new saves before writing. It does not repair previously damaged saves.

## Edit without a device

1. Download [City Designer](https://github.com/mdmarinato/MDMA/releases/download/v0.6.2/MDMA-City-Designer-0.6.2.html) or save [backup.html](backup.html) with the GitHub **Download raw file** button. Open the saved HTML in a browser.
2. Start from the factory set or choose **Open JSON**. A set holds Búzios, Rio, Ibiza and up to five additional cities. Choose an unused recipe and click **Add city** to create one.
3. Select the active city. Set tempo, root, scale, swing, scene and drum variation. Click a step to change it. The grid includes the original drum pattern and any edits, even when a city borrows drums from another city.
4. Choose **Export JSON**. The file contains the whole set, including the active city. Share that file to exchange a set. Closing the tab discards edits that have not been exported.

The summary counts shared edit records across the whole set. Shapes, rules, parameter locks and groups of melodic steps use the same 16 slots. Toggling a drum hit changes the pattern mask without using a slot. The editor rejects duplicate and out-of-range step records even if the checksum matches.

## Transfer over USB

Connect the FM-1. Use a browser with Web MIDI support, click **Connect MIDI**, grant SysEx access and choose the FM-1 for input and output.

- **Download cities as JSON** reads the device, including unsaved edits. Use **Open JSON** to edit that file.
- **Restore this set to FM-1** sends the set currently shown. Stop playback, confirm the list of cities and wait for completion. A restore replaces the main save and removes any cities absent from the set. The separate POINT save is kept.
- If the cable disconnects or verification fails, keep your backup. Check the device state before retrying. The 0.6.2 firmware acknowledges success after reading the committed data back from flash.

This editor uses native 4,072-byte MGR6 backups. Older firmware can reject new melodic steps, rules and locks. Use your original backup for a downgrade.

[Performance controls](performance.md) · [Security and privacy](../.github/SECURITY.md) · [Documentation](README.md)

MDMA by [mdmarinato](https://github.com/mdmarinato)
