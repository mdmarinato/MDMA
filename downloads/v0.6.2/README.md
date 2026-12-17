# MDMA 0.6.2 for M-VAVE FM-1

**Pre-release for hardware evaluation.** [Play in FM-1 Emu](https://joakimeriksson.github.io/fm1-emu/?package=https%3A%2F%2Fraw.githubusercontent.com%2Fmdmarinato%2FMDMA%2Fv0.6.2%2Fdownloads%2Fv0.6.2%2Fmdma-0.6.2.fwsc&name=MDMA%200.6.2&mhz=100) and press **Start**, then **PLAY/STOP**. The previous release is [0.5.7](https://github.com/mdmarinato/MDMA/releases/tag/v0.5.7).

- Switch Prisma and Classic with REC in LIST. See the active bank and values, K1–K4 in EDIT and snapshot status in ARP.
- Turn MIX or FX one click at a time for precise changes. Spin faster for larger moves. EQ stays at 1 dB per click.
- Mute and solo drum lanes, program melodic steps, rolls and locks, chain scenes, snapshot mixes and learn MIDI CCs.
- Use City Designer to edit JSON offline. Keep the original export before upgrading. Older firmware may reject newer edits. POINT is separate.
- Under heavy load, the audio guard can reduce polyphony, fade out reverb and render drums at half rate. Check MIXER → REC for peak time and guard status.

The 100 MHz emulator completed the 40-second stress run with zero late blocks out of 6,891. Peak time reached 5,761.08 µs of 5,802.67 µs. Physical installation, sustained audio, USB, TRS and recovery remain unverified.

Download the firmware and SHA256SUMS together. Run `sha256sum -c SHA256SUMS` to verify the firmware. Open the optional HTML editor locally.

[Install](https://github.com/mdmarinato/MDMA/blob/v0.6.2/docs/install.md) · [Controls](https://github.com/mdmarinato/MDMA/blob/v0.6.2/docs/controls.md) · [Test results and design notes](https://github.com/mdmarinato/MDMA/blob/v0.6.2/docs/release-0.6.2.md) · [Hardware checklist](https://github.com/mdmarinato/MDMA/blob/v0.6.2/docs/roadmap.md)

MDMA by [mdmarinato](https://github.com/mdmarinato)
