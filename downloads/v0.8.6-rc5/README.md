# MDMA 0.8.6-rc5 for FM-1

[Download test firmware](https://raw.githubusercontent.com/mdmarinato/MDMA/d69a5ae7c834de15493546f5c0829b089a82b631/downloads/v0.8.6-rc5/mdma-0.8.6-rc5.fwsc) · [City Designer](https://raw.githubusercontent.com/mdmarinato/MDMA/d69a5ae7c834de15493546f5c0829b089a82b631/docs/backup.html) · [Checksum](SHA256SUMS)

Back up projects and start at low volume. This image awaits physical validation. Use [installation instructions](../../docs/install.md) and the [device checklist](../../docs/hardware.md). Stable firmware remains 0.8.5.

GLO → Advanced opens with OCT+. Turn SELECT to choose a section. OCT- backs out. [Native controls and limits](../../docs/advanced.md) cover radio sharing, USB monitoring and differences from RC1.

## Radio and display test

Join Wi-Fi, open [Radio](../../docs/advanced.md#radio), press OCT+ and type the displayed address and code in a phone or computer browser on the same network. Play a file, Nightride or FIP. Keep the browser open. Press ENV on the Radio page to close the connection.

Check the startup colors and brightness, the MIDI Learn page and the network keyboard during playback. The two reported RC2 resets still require testing. Try ALGORITHM in Mixer, FX, EQ and Dynamics. [Software checks](../../docs/qualification.md) · [Licenses](../../firmware/notices/README.md)

## USB recording test

Disable input monitoring in the recording software. Start a synth pattern and one wireless source. Open Advanced → USB Audio. Knob 1 controls computer playback. Use knob 2 to record four short clips.

| Source | Expected recording |
| --- | --- |
| MIX | Synth and active wireless audio |
| SYNTH | Instrument only |
| RADIO | Bluetooth or Wi-Fi only |
| SILENT | Silence |

The local monitor should keep playing throughout. Computer playback should never feed its own recording. The selection resets to MIX at startup.
