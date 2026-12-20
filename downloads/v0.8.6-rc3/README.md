# MDMA 0.8.6-rc3 for FM-1

[Download test firmware](https://raw.githubusercontent.com/mdmarinato/MDMA/8219d47938ac10c6b50eaf34f79abc84c64b77ee/downloads/v0.8.6-rc3/mdma-0.8.6-rc3.fwsc) · [City Designer](https://raw.githubusercontent.com/mdmarinato/MDMA/8219d47938ac10c6b50eaf34f79abc84c64b77ee/docs/backup.html) · [Checksum](SHA256SUMS)

Back up projects and start at low volume. This image awaits physical validation. Use [installation instructions](../../docs/install.md) and the [device checklist](../../docs/hardware.md). Stable firmware remains 0.8.5.

GLO → Advanced opens with OCT+. Turn SELECT to choose a section. OCT- backs out. [Native controls and limits](../../docs/advanced.md) cover radio sharing, USB monitoring and differences from RC1.

## USB recording test

Disable input monitoring in the recording software. Start a synth pattern and one wireless source. Open Advanced → USB Audio. Knob 1 controls computer playback. Use knob 2 to record four short clips.

| Source | Expected recording |
| --- | --- |
| MIX | Synth and active wireless audio |
| SYNTH | Instrument only |
| RADIO | Bluetooth or Wi-Fi only |
| SILENT | Silence |

The local monitor should keep playing throughout. Computer playback should never feed its own recording. The selection resets to MIX at startup.
