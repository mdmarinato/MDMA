# Roadmap

[RETOMADA · fila atual, skills e próxima rodada](../RETOMADA.md) · `make resume`

## MDMA 1.3.0 — current priorities

The [full stock release](../downloads/v1.3.0/README.md) includes the matching source kit. Next steps follow the [device checklist](hardware.md). Native radio, its extra compiler runtime and experimental MIDI roles remain separate.

## MDMA 1.2.9 — earlier priorities

- **Complete:** release, reproduced OP11 layer regression, eight-city emulator scenario, native reproducible builds, host checks, CI/CodeQL and artifact integrity. [Release evidence](qualification.md).
- **P0 — physical:** run the hash-bound device sheet for OP11 and each of the six synth keys in LIST, MAP and MIXER. Generate eight cities, verify the cap and quiet city change; explicitly save all cities, wait for verified completion and reboot. Check persistence using disposable data or a verified backup.
- **P1 — physical:** recovery and Reader/Big Screen, independent Vocal/Sample strips and all eight at once, external USB/TRS/BLE clock and audio, Wi-Fi/Radio, long session and actual dynamic memory/timing. Use the [single-visit bench](revisao-2/bancada-unica.md); missing equipment is UNTESTED or BLOCKED.
- **P2 — deferred until qualification:** independent Labs experiments and new features. No new image or release is needed for the documentation/qualification work; preserve the published tag and rollback.

## Historical MDMA 1.0.0 device priorities

1. Start with a backup, the [release digest](../firmware/release.sha256) and the [device checklist](hardware.md). Record revision, source, cable, clock and observed behavior. The release still needs physical qualification.
2. Interrupt replacement takes in WAIT, during recording and at READY. Check recovery, spoken feedback and local control. Test each source separately before combining routes.
3. Compare Vocal and Sample envelopes and tremolo under load, then return to neutral and check for level jumps. Test the [MIDI adapter](rc/deck-link.md) with a monitor before connecting MDJ or FM Sampler.
4. Check USB restore on a spare set and measure stack use, timing and battery behavior on the FM-1. Keep previously verified packages and exports for rollback.

## Revision 2 · PR 41

Follow the [capture audit](revisao-2/auditoria-native.md). Test recovery and speech, then source isolation and balance. Measure stack and timing before adding history. See [E0–E8](revisao-2/README.md#quadro-de-trabalho).

## Archived MDMA 0.9.9 test priorities

1. Run the [short device checklist](hardware.md) on a backed-up FM-1. Confirm speech intelligibility and distinguish the boot click from the generated phrase with Silent Startup.
2. Exercise Sample, Vocal, MIDI Monitor and all three skins during playback. Retest the Radio crash and reconnection with a local file before the live stations.
3. Follow the [AC791N engineering notes](ac791n.md). Measure actual sample clock drift, tail latency and stack use before considering an FFT analyzer or accelerator work. Preserve the existing pin and flash layouts.
4. Keep the official 0.8.5 available until hardware sign-off and a separate release decision.

## Archived hardware follow-up for 0.9.9

1. Retest the RC5 and RC7 Radio crashes with the [device checklist](hardware.md). Check both wireless startup paths and the GLO shortcut and panel lights. Start with a local file, then a live station, then a groove. Record any fault codes. Repeat MIDI Learn and the Wi-Fi keyboard, which had separate reset reports on RC2.
2. Verify each [native section](advanced.md#sections) on the device. Track missing functions separately from features awaiting physical tests. Recheck memory and audio deadlines under load.
3. Track any gaps against the RC1 feature list. Record the digest and hardware revision with each result.

## Accessibility on hardware

The [USB accessibility tools](accessibility.md) are included in 0.9.6. Test Reader speech, repeat, confirmation prompts and single-control updates with a screen reader user. Test Big Screen in all three skins while playing and recording. Confirm that wireless credentials and codes stay private. Check audio timing and memory under load.

## Archived RC1 test plan

1. [Test the candidate](../downloads/v0.8.6-rc1/README.md) on a backed-up FM-1. Verify isolation, save recovery, navigation, recording, USB, Bluetooth, Wi-Fi and endurance in the [RC1 review](release-review.md#rc1-archive).
2. Resolve any reproducible failures in a separate candidate. Keep the raw link and checksum for each shared build fixed. Record hardware, negotiated codecs, test duration and unsupported cases.
3. Obtain owner sign-off before preparing an official package. Rebuild, verify and retest the exact release image. Keep 0.8.5 public while testing.

## After device qualification

- Improve independent Wi-Fi setup for blind players while keeping credentials and pairing codes off the shared display.
- Prototype rhythm transfer with preview, cancel and undo, followed by knob recording into step locks. Check space before modifying a pattern.
- Consider a read-only compatibility report before project restore and four favorite live controls. Measure audio headroom before adding voices.
- Keep any work on internet radio, sample transfer, module slots or bootloaders separate from the current project format.

[Current controls](controls.md) · [Advanced modes](advanced.md) · [FM-1 research](fm1-ecosystem.md) · [Release history](../CHANGELOG.md)
