# MDMA for M-VAVE FM-1

Performance firmware with six layers, four scenes per city and a 16-step drum sequencer. **0.5.7** is the current release. It identifies itself over USB as **MDMA FM-1** and reports `FM-1_63620001` to the updater.

**[Download mdma-0.5.7.fwsc](https://github.com/mdmarinato/MDMA/raw/refs/tags/v0.5.7/downloads/v0.5.7/mdma-0.5.7.fwsc)**

[Install and verify](docs/install.md) · [Controls guide](docs/controls.md) · [Documentation](docs/README.md) · [Release notes](https://github.com/mdmarinato/MDMA/releases/tag/v0.5.7)

## Back up and restore cities

Download the [city backup tool](https://raw.githubusercontent.com/mdmarinato/MDMA/main/docs/backup.html) as `backup.html` and open it in Chrome or Edge. Connect the FM-1 over USB, select **Connect MIDI**, allow SysEx access and choose the FM-1 input and output. Select **Download cities as JSON** to save a copy. To restore, stop playback and select the JSON file. Restoring replaces the cities on the device.

## Support and contributions

Ask setup and performance questions in [Discussions](https://github.com/mdmarinato/MDMA/discussions). To report unexpected firmware behavior, [open a bug report](https://github.com/mdmarinato/MDMA/issues/new?template=bug_report.md). See the [contribution guide](.github/CONTRIBUTING.md) for development and testing conventions.
