# MDMA 0.9.6 for M-VAVE FM-1 · test build

**[Download firmware](https://raw.githubusercontent.com/mdmarinato/MDMA/62b3aec1608df891f9dd2e9c142e5fec4f1f2284/downloads/v0.9.6/mdma-0.9.6.fwsc)** · [Matching City Designer](https://raw.githubusercontent.com/mdmarinato/MDMA/62b3aec1608df891f9dd2e9c142e5fec4f1f2284/docs/backup.html) · [SHA-256](SHA256SUMS) · [Memory](memory.json)

This is a hardware test build. [0.8.5 remains official](../v0.8.5/README.md). [Back up your cities](../../docs/backup.md) and keep the original JSON. Use the [USB updater](../../docs/install.md) with MASTER low. Check `FM-1_63770001` and the SHA-256 before installing.

| File | SHA-256 |
| --- | --- |
| `mdma-0.9.6.fwsc` | `ecaa6ef13ac8a30b6bee732f5a35057b11112d40c9c9f7741a9b049195121531` |
| `backup.html` | `e1b55ea4e83e6e8497cc0db83047c2beabab35c6b5a607b40cbf171c652f018d` |

## Performance tools

- Sample and Vocal now have level meters, mix controls and scene effects. [Capture a sample or copy a phrase](../../docs/creative-tools.md). The recording is shared across cities. Save your source audio separately.
- [City Designer](../../docs/backup.md) can import WAV audio and export browser-rendered stems. The six modeled instruments and optional WAV exclude the hardware Sample and Vocal layers.
- [Live Visual](../../docs/live.md) records the display and optional audio over USB. Export timestamped MIDI, Reader events and markers for editing. The log covers transmitted events only.

## First run

1. The startup voice speaks “MDMA. Make music, not projects.” For animation only, check **GLO → Display → Silent Startup** with ALGORITHM. These options commit when idle with wireless and USB playback off. Wait for the pending message to clear before switching off.
2. Start the [screen saver](../../docs/skins.md#display) immediately with **GLO → Display → Start Saver → OCT+**. Its normal defaults are five minutes, normal speed and random city colors. Use **GLO → Skin** and turn ALGORITHM to choose Classic, Prisma or Fractal.
3. Open [Vocal](../../docs/creative-tools.md#vocal) in LIST. EDIT opens text entry. REC clears the draft, SELECT chooses letters, OCT+ inserts, SEL applies and auditions. Tap SEQ to change ONCE, LOOP or BEAT. Sample and Vocal are session layers.
4. Check [Sample](../../docs/creative-tools.md#sampler), [MIDI Monitor](../../docs/midi-monitor.md) and [Radio](../../docs/advanced.md#radio). Share the exact firmware hash and fault-screen values for any reset. Keep pairing codes and addresses private.

[Results](../../docs/qualification.md) · [Hardware checklist](../../docs/hardware.md) · [Source](https://github.com/mdmarinato/MDMA/tree/62b3aec1608df891f9dd2e9c142e5fec4f1f2284) · [Credits and licenses](../../docs/licenses.md)
