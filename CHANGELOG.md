# Release history

## 0.8.6-rc5 · hardware testing

- Add an optional [Radio page](docs/advanced.md#radio) served on the local network. The browser decodes a station or file. The instrument receives stereo PCM and can request station changes.
- Share the Global viewport with Advanced, correct OCT+ prompts and give ALGORITHM city control in Mixer, FX, EQ and Dynamics.
- Show session Bluetooth devices by short address suffix. Distinguish pairing, ready, connected and closing states.
- Apply the ST7789V startup sequence from Dinghy 0.6.1 and service incoming audio while the LCD transfers strips. The reported RC2 resets still need a physical retest.
- Keep the 0.8.5 release and project format. RC4 identifies a separate experimental branch. [Download the RC5 test build](downloads/v0.8.6-rc5/README.md).

## 0.8.6-rc3 · archived

USB Audio knob 2 selects MIX, SYNTH, RADIO or SILENT for recording. The host monitor stays out of the recording.

## 0.8.6-rc2 · archived

Advanced now runs inside the instrument with both skins. OCT+ accepts and OCT- returns. The ENV bank retains its short label. Bluetooth and Wi-Fi share one radio. See [test instructions](downloads/v0.8.6-rc2/README.md).

## 0.8.6-rc1 · archived

- Enter Bluetooth, Wi-Fi, Mixer, USB output, FX chain / EQ, Dynamics, MIDI controller and Visualizers from [GLO → Advanced](docs/advanced.md). Review the restart and hold HOME + GLO for one second, then release to return.
- Block a restart during playback, an active take, pending storage work or unsaved project edits. Check the compressed runtime before starting it.
- Receive local stereo PCM over Wi-Fi on request. Mask password entry and report failed network storage or unavailable ports.
- Check eight round trips in FM-1 Emu and verify that all five instrument save pairs are unchanged. [Physical tests remain open](docs/release-review.md).

- Use OCT- and OCT+ for layer selection in Tuning, Mutes and Scope on both skins.
- Turn off RECORD MONITOR in GLO to record white keys without auditioning them over playback.
- Group Global settings with inline headings. Keep FX, EQ, ENVELOPE and the physical octave button labels consistent.

## 0.8.5

- Shape, mix and modulate the selected layer from all three stage views. Hold EDIT to perform a temporary transition across the mix.
- Hold GLO for contextual help. Switch MAP between LIVE VIEW and STATIC VIEW. Prisma uses bars and dots on stage. Classic includes exact values.
- Select drum scenes manually, audition generated rhythms with the drum layer off and record a 16-step take while playing.
- Copy and paste drum or melodic patterns. Use City cycles and 64 shared step records in MGR7. Back up the last saved set over USB before conversion.
- Use one firmware for both skins and a matching offline City Designer.

[Download and upgrade](downloads/v0.8.5/README.md) · [Software checks](docs/qualification.md) · [Earlier changes through 0.8.2](https://github.com/mdmarinato/MDMA/blob/v0.8.2/CHANGELOG.md)

## 0.5.7

[First public release](downloads/v0.5.7/README.md) · [Original source](https://github.com/mdmarinato/MDMA/tree/v0.5.7)
