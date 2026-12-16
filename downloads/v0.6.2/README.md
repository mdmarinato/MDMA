# MDMA 0.6.2 for M-VAVE FM-1

**Test build for hardware evaluation.** [Download firmware](https://raw.githubusercontent.com/mdmarinato/MDMA/b8d9eed26065ccfdd02da3e3ed9ee18817ebee76/downloads/v0.6.2/mdma-0.6.2.fwsc) · [Checksum](https://raw.githubusercontent.com/mdmarinato/MDMA/b8d9eed26065ccfdd02da3e3ed9ee18817ebee76/firmware/release.sha256) · [Play in FM-1 Emu](https://joakimeriksson.github.io/fm1-emu/?package=https%3A%2F%2Fraw.githubusercontent.com%2Fmdmarinato%2FMDMA%2Fb8d9eed26065ccfdd02da3e3ed9ee18817ebee76%2Fdownloads%2Fv0.6.2%2Fmdma-0.6.2.fwsc&name=MDMA%200.6.2&mhz=100)

One firmware contains both display skins. Press **Start** in the emulator, then **PLAY/STOP** on the virtual FM-1.

- Switch Prisma and Classic with REC in LIST. See the active bank and values, K1–K4 in EDIT and snapshot status in ARP.
- Turn MIX or FX one click at a time for precise changes. Spin faster for larger moves. EQ stays at 1 dB per click.
- Mute and solo drum lanes, program melodic steps, rolls and locks, chain scenes, snapshot mixes and learn MIDI CCs.
- Use City Designer to edit JSON offline. Keep the original export before upgrading. Older firmware may reject newer edits. POINT is separate.
- Under heavy load, the audio guard can reduce polyphony, fade out reverb and render drums at half rate. Check MIXER → REC for peak time and guard status.

Physical installation, sustained audio, USB, TRS and recovery remain unverified. Back up your cities before installing. Follow the [installation guide](../../docs/install.md) to verify the firmware. The repository's `SHA256SUMS` uses paths relative to the repository root.

[Controls](../../docs/controls.md) · [Test results](../../docs/release-0.6.2.md) · [Hardware checklist](../../docs/roadmap.md)
