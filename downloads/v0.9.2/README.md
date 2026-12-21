# MDMA 0.9.2 for M-VAVE FM-1

Play a groove while you listen to a station, mix the synth with a Bluetooth source or record over USB. Double-tap **GLO** to open Advanced without leaving the instrument.

[Download firmware](https://raw.githubusercontent.com/mdmarinato/MDMA/3ef3a5986ed01287b6d8d92de6320426509e05bd/downloads/v0.9.2/mdma-0.9.2.fwsc) · [Firmware checksum](https://raw.githubusercontent.com/mdmarinato/MDMA/3ef3a5986ed01287b6d8d92de6320426509e05bd/downloads/v0.9.2/SHA256SUMS) · [City Designer](https://raw.githubusercontent.com/mdmarinato/MDMA/3ef3a5986ed01287b6d8d92de6320426509e05bd/docs/backup.html) · [Install and recover](https://github.com/mdmarinato/MDMA/blob/a0210ac75ff0ceee465d1f88dc82ed5ac37030d3/docs/install.md)

## Before installing

1. [Back up your cities](https://github.com/mdmarinato/MDMA/blob/a0210ac75ff0ceee465d1f88dc82ed5ac37030d3/docs/backup.md). Keep the original JSON and your previous firmware. A main export excludes CITY BACKUP and Wi-Fi credentials. Saving an older set with ALL CITIES can convert it to MGR7. Check [compatibility and rollback](https://github.com/mdmarinato/MDMA/blob/a0210ac75ff0ceee465d1f88dc82ed5ac37030d3/docs/production.md#step-memory-and-migration) before saving.
2. Verify the file below. Select the numbered firmware in the [FM-1 Firmware Hub](https://thefirmwarehub.com/firmware/mdma). The package ID is `FM-1_63770001`. The earlier 0.8.6 test builds use a different ID. Stop if the selected version or checksum differs.
3. Use a spare project, start with MASTER low and turn off host monitoring. Test playback and saving before a live set.

```text
9f749ac03afc115006ee7ce94f765d305366e207adaec0a1054b562a09670289  mdma-0.9.2.fwsc
8f81084fb7f8e3a88e25f48c91562600bf2ad095de137b294c3116a2c31ead04  MDMA-City-Designer-0.9.2.html
```

## Changes since 0.8.5

- **Panel** — Tap GLO once for Global, twice for Advanced or hold it for Help. Turn SELECT to highlight a section, press OCT+ to enter and OCT- to go back. Prisma and Classic share the controls. Short ADV, ENV, BT and USB titles leave room for playback and tempo. The display driver includes support for newer panels.
- **Audio** — Mixer, FX, EQ and Meters share the selected layer. Dynamics controls the master mix. Set USB playback with knob 1 and choose MIX, SYNTH, RADIO or SILENT for USB recording with knob 2. MIDI Learn uses OCT+ to arm and OCT- to cancel.
- **Radio** — Join a trusted 2.4 GHz WPA2 network. Choose OPEN RADIO LOGIN, enter the address and code on a phone or computer, then play a local file or try Nightride, FIP or FIP Electro. Keep the tab visible. Press ENV on Radio or the login screen to close it. Direct UDP audio is a separate input.
- **Bluetooth** — Turn Wi-Fi off. Press OCT+ in Bluetooth to enable the receiver. READY allows a known device to reconnect during this session. Press OCT+ again for 60 seconds of PAIRING and choose FM1 BT Receiver. Look for CONNECTED. Pair again after power cycling.
- **Accessibility** — Connect [FM-1 Reader](https://charlesvestal.github.io/fm1-reader/) or [Big Screen v2](https://github.com/pfkellogg/fm1-big-screen) via USB MIDI. The computer handles speech or magnification. Sensitive wireless pages are hidden from the mirror and spoken prompts omit private details.

## Limits and testing

Bluetooth and Wi-Fi share one radio. The local player uses HTTP on your private network. Never forward its port. Browser restrictions and station availability can affect playback. Network audio pauses autosave. Close the session and allow 33 seconds of silence before switching off.

Earlier candidates had reports of wireless resets. The firmware checks power settings before wireless startup and reduces display updates while listening. These checks cannot establish reliability on every FM-1. The numbered package has software verification and earlier candidates received device feedback. A complete physical pass on this exact file remains unconfirmed. Stop after a reset or power warning and [report the steps](https://github.com/mdmarinato/MDMA/issues/new?template=bug_report.md) without codes or network details.

[Controls](https://github.com/mdmarinato/MDMA/blob/a0210ac75ff0ceee465d1f88dc82ed5ac37030d3/docs/controls.md) · [Advanced guide](https://github.com/mdmarinato/MDMA/blob/a0210ac75ff0ceee465d1f88dc82ed5ac37030d3/docs/advanced.md) · [Software results](https://github.com/mdmarinato/MDMA/blob/a0210ac75ff0ceee465d1f88dc82ed5ac37030d3/docs/qualification.md) · [Hardware checklist](https://github.com/mdmarinato/MDMA/blob/a0210ac75ff0ceee465d1f88dc82ed5ac37030d3/docs/hardware.md)

## Credits and source

MDMA firmware and City Designer by [mdmarinato](https://github.com/mdmarinato). Thanks to zvenson for Dinghy, Leo Kuroshita and Hügelton Instruments for Felucca, Jake Handy for display research, maxravedj for Audio Router, Charles Vestal for fm1-base, FM-1 Radio and Reader, Henri David for the Optimist radio stacks, Kerem Kilic and Charles Vestal for loader work, pfkellogg for Big Screen and Joakim Eriksson for FM-1 Emu. Thanks to the lwIP and Radio Browser contributors, station providers and FM-1 testers.

Independent GPL-3.0-only firmware. Upstream components retain their respective notices. [Archived source](https://github.com/mdmarinato/MDMA/tree/a0210ac75ff0ceee465d1f88dc82ed5ac37030d3) · [Reproduce the build](https://github.com/mdmarinato/MDMA/blob/a0210ac75ff0ceee465d1f88dc82ed5ac37030d3/docs/build.md) · [Project credits](https://github.com/mdmarinato/MDMA/blob/a0210ac75ff0ceee465d1f88dc82ed5ac37030d3/docs/licenses.md) · [Third-party licenses](https://github.com/mdmarinato/MDMA/blob/a0210ac75ff0ceee465d1f88dc82ed5ac37030d3/firmware/notices/README.md)
