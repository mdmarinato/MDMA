# MDMA for M-VAVE FM-1

MDMA is independent performance firmware for the M-VAVE FM-1 with six sound layers and a 16-step drum sequencer. Each city stores its own settings and four drum scenes for live switching.

**[Download MDMA 0.5.7](https://github.com/mdmarinato/MDMA/releases/download/v0.5.7/mdma-0.5.7.fwsc)**

[Install and verify](docs/install.md) · [Controls](docs/controls.md) · [Build from source](docs/build.md) · [Release notes](https://github.com/mdmarinato/MDMA/releases/tag/v0.5.7)

## Back up and restore cities

1. Save and open the [city backup tool](https://raw.githubusercontent.com/mdmarinato/MDMA/main/docs/backup.html) as `backup.html` in a browser with Web MIDI and SysEx support.
2. Connect the FM-1 by USB. Click **Connect MIDI**, allow SysEx access and select the FM-1 for input and output.
3. Click **Download cities as JSON** to save the current setup, including unsaved edits. To restore, stop playback, choose the JSON file, click **Restore cities to FM-1**, and wait for confirmation.

**Restoring replaces the main city save and removes generated cities absent from the backup.** Download a fresh backup to keep your current edits. **POINT** uses a separate save.

## Support

[Discussions](https://github.com/mdmarinato/MDMA/discussions) · [Report a bug](https://github.com/mdmarinato/MDMA/issues/new?template=bug_report.md) · [Contributing](.github/CONTRIBUTING.md) · [Documentation](docs/README.md)

## Attribution and use

MDMA is an independent community firmware by mdmarinato, based on Dinghy and distributed under GPL-3.0-only. [License](LICENSE) · [Dinghy credits and third-party notices](https://github.com/zvenson/dinghy/blob/ea1b6bf5973b11f9b4b806d08155602aaa0b505e/LICENSING.md)
