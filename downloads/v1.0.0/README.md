# MDMA 1.0.0

Performance firmware for the M-VAVE FM-1. Back up your cities before updating. Start at low volume. PLAY can start the drums even when SAMPLE is empty.

## Install

- [Download mdma-1.0.0.fwsc](https://github.com/mdmarinato/MDMA/releases/download/v1.0.0/mdma-1.0.0.fwsc) · [Firmware SHA-256](https://github.com/mdmarinato/MDMA/releases/download/v1.0.0/SHA256SUMS) · [USB installation and recovery](https://github.com/mdmarinato/MDMA/blob/v1.0.0/docs/install.md)
- [City Designer](https://github.com/mdmarinato/MDMA/releases/download/v1.0.0/MDMA-City-Designer-1.0.0.html) · [Live Visual](https://github.com/mdmarinato/MDMA/releases/download/v1.0.0/MDMA-Live-Visual-1.0.0.html)

## Play

1. Select VOCAL or SAMPLE. Press EDIT once for SOUND, twice for the editor. EDIT + FX also opens the editor.
2. Use ENV for attack, decay, sustain and release. Use LFO for tremolo rate, depth, shape and phase. Return depth to zero to disable tremolo.
3. Change ALGORITHM to choose the next sample format without changing the recorded take. In SEQ, choose FREE, DERIVE or USER.
4. Record your performance separately. Audio, vocal phrases and session modulation remain in RAM.

## Verification

The numbered FM-1_63770001 package matches RC9 sample for sample across PLAY and six-layer runs at 60 and 100 MHz. The earlier RC5 and RC8 differ during the 100 MHz six-layer run when the adaptive load guard changes timing. See the [software results](https://github.com/mdmarinato/MDMA/blob/v1.0.0/docs/qualification.md).

Device qualification remains open for take recovery, output levels, USB, Bluetooth, Radio and Reader speech. The [optional MIDI adapter](https://github.com/mdmarinato/MDMA/blob/v1.0.0/docs/rc/deck-link.md) has simulated port tests. End-to-end MDJ and FM Sampler checks require the respective devices. Keep a verified previous image for rollback.
