# MDMA 1.0.0

The original GitHub Release was removed. The firmware and companion downloads below are pinned to the preserved source commit; their bytes match the previously recorded hashes. The repository checksum uses a path relative to the repository root.

Performance firmware for the M-VAVE FM-1. Back up your cities before updating. Start at low volume. PLAY can start the drums even when SAMPLE is empty.

## Install

- [Download mdma-1.0.0.fwsc](https://raw.githubusercontent.com/mdmarinato/MDMA/38ae234bf6821da7e5c70ee6ff15eb1979aafdad/downloads/v1.0.0/mdma-1.0.0.fwsc) · [Firmware SHA-256](SHA256SUMS) · [USB installation and recovery](https://github.com/mdmarinato/MDMA/blob/v1.0.0/docs/install.md)
- [City Designer](https://raw.githubusercontent.com/mdmarinato/MDMA/38ae234bf6821da7e5c70ee6ff15eb1979aafdad/docs/backup.html) · [Live Visual](https://raw.githubusercontent.com/mdmarinato/MDMA/38ae234bf6821da7e5c70ee6ff15eb1979aafdad/docs/live.html)

## Play

1. Select VOCAL or SAMPLE. Press EDIT once for SOUND, twice for the editor. EDIT + FX also opens the editor.
2. Use ENV for attack, decay, sustain and release. Use LFO for tremolo rate, depth, shape and phase. Return depth to zero to disable tremolo.
3. Change ALGORITHM to choose the next sample format without changing the recorded take. In SEQ, choose FREE, DERIVE or USER.
4. Record your performance separately. Audio, vocal phrases and session modulation remain in RAM.

## Verification

The numbered FM-1_63770001 package matches RC9 sample for sample across PLAY and six-layer runs at 60 and 100 MHz. The earlier RC5 and RC8 differ during the 100 MHz six-layer run when the adaptive load guard changes timing. See the [software results](https://github.com/mdmarinato/MDMA/blob/v1.0.0/docs/qualification.md).

Device qualification remains open for take recovery, output levels, USB, Bluetooth, Radio and Reader speech. The [optional MIDI adapter](https://github.com/mdmarinato/MDMA/blob/v1.0.0/docs/rc/deck-link.md) has simulated port tests. End-to-end MDJ and FM Sampler checks require the respective devices. Keep a verified previous image for rollback.
