# MDMA for M-VAVE FM-1

MDMA is performance firmware with six sound layers and a 16-step drum sequencer. Each city has its own settings and patterns, including four drum scenes you can switch between while playing.

**[Download mdma-0.5.7.fwsc](https://github.com/mdmarinato/MDMA/raw/refs/tags/v0.5.7/downloads/v0.5.7/mdma-0.5.7.fwsc)**

[Install and verify](docs/install.md) · [Controls guide](docs/controls.md) · [Documentation](docs/README.md) · [Release notes](https://github.com/mdmarinato/MDMA/releases/tag/v0.5.7)

## Back up and restore cities

1. Save the [city backup tool](https://raw.githubusercontent.com/mdmarinato/MDMA/main/docs/backup.html) as `backup.html`. Open it in your preferred browser (like Chrome or Firefox). The browser must allow Web MIDI and SysEx access for the local file.
2. Connect the FM-1 by USB. Select **Connect MIDI**, allow SysEx access and choose the FM-1 in both MIDI lists.
3. To back up, select **Download cities as JSON**. The file captures the current city setup, including edits you have yet to save.
4. To restore, stop playback, choose the JSON file, select **Restore cities to FM-1** and confirm. Wait for the tool to confirm the restore.

**Restoring a backup replaces the FM-1’s main city save with the contents of the JSON file.** This overwrites city settings and pattern edits and removes any generated cities absent from the file. The separate **POINT** save stays intact. To keep your current setup, download a fresh backup before restoring.

## Support and contributions

Ask setup and performance questions in [Discussions](https://github.com/mdmarinato/MDMA/discussions). To report unexpected firmware behavior, [open a bug report](https://github.com/mdmarinato/MDMA/issues/new?template=bug_report.md). See the [contribution guide](.github/CONTRIBUTING.md) for development and testing conventions.

## Attribution and use

MDMA is independent community firmware for the FM-1. The project has no affiliation with or endorsement from M-VAVE.

MDMA modifications copyright © 2024 mdmarinato. MDMA builds on Dinghy and is distributed under the GNU General Public License version 3 only. See the Dinghy credits for upstream components and their license notices. [Dinghy credits](https://github.com/zvenson/dinghy/blob/ea1b6bf5973b11f9b4b806d08155602aaa0b505e/LICENSING.md) · [MDMA license](LICENSE)
