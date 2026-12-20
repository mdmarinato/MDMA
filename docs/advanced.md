# Advanced · development build

[Controls](controls.md) · [RC1 guide](https://github.com/mdmarinato/MDMA/blob/f4600c1/docs/advanced.md) · [Device tests](release-review.md)

Open **GLO → ADVANCED** with **OCT+**. Turn **SELECT** to choose a row. Press **OCT+** to enter and **OCT-** to go back. Hold **GLO** for help.

## Instrument tools

These pages use the current project and skin. Playback continues. The layer controls edit the same values as the performance banks.

| Page | Controls |
| --- | --- |
| Scope | Waveform, spectrum and stereo peaks. Turn SELECT to change views. |
| Phase | Stereo vectorscope. Mono is vertical. Opposite polarity is horizontal. |
| Levels | Inspect all six layers and the limiter indicator. |
| Mixer | SELECT changes layer. KNOB1–KNOB4 set volume, pan, filter and resonance. |
| FX | Reverb, delay, phaser and drive on the selected layer. |
| EQ | Low, low mid, high mid and high. The flat setting is 9. |
| MIDI CC | KNOB1–KNOB4 send absolute USB controller values 16–19. Values start at 64 each session. |
| Dynamics | Duck depth, attack, release and limiter lookahead in milliseconds. These are Studio settings. |
| Files | Use City Designer over USB MIDI. OCT+ stops playback for a saved read or restore. OCT- returns. |
| USB Out | SELECT previews a route. OCT+ applies it. OCT- discards a pending choice and returns. |

USB Out sends the post-MASTER mix to a recording host. Choose stereo, mono sum, left or right on both channels, swapped stereo or USB mute. The speaker signal stays unchanged. Stereo is the startup default. Check the actual host rate, latency and channel order on the device.

## Wireless status

Open **GLO → ADVANCED → WI-FI** in either skin. Opening the page keeps playback running. If playing, press **OCT+** to stop, then **OCT+** again to scan. Playback stays stopped. During the scan, **OCT-** cancels. Otherwise it returns to the menu. Turn **SELECT** to browse results.

RC4 listens for 2.4 GHz beacons on channels 1–13 for about 2.3 seconds plus calibration time. It shows up to 12 distinct names, strongest first. Hidden networks are skipped. Characters outside printable ASCII appear as question marks. No credentials are collected. There is no connection, internet audio or wireless file transfer yet.

**RADIO ERROR** means initialization or receive DMA failed. The emulator reaches this path. Reception on an FM-1 remains unverified. See [the handoff](../retomada.md) for the native radio port and [RC1](https://github.com/mdmarinato/MDMA/blob/f4600c1/docs/advanced.md) for the earlier restart-based design.
