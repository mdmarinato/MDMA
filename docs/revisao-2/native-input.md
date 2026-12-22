# FM-1 native SAMPLE input and DECK

This development image belongs to [PR 41](https://github.com/mdmarinato/MDMA/pull/41). Check [the development hash](../../firmware/history/development.sha256) before testing. The public beta has different controls.

## Record a take

1. Back up your cities. Use disposable audio and start with the monitor low. For Bluetooth, pair a phone in receiver mode first. For USB, send audio from the host and disable DAW input monitoring to avoid feedback. For Radio or UDP, start the stream.
2. In LIST select SAMPLE and press REC to open Capture. K1 chooses CHOP, K2 chooses LOOP, and K3 selects RADIO / UDP, BLUETOOTH or USB. In the RC8 list, ALGORITHM chooses the next take format without converting the recorded audio. Choosing a source does not pair or connect it.
3. Press REC. Confirm replacement only with disposable material. An armed LOOP can wait for the downbeat. K1–K3 and ALGORITHM lock during the take. OCT− cancels. A valid stream of zeros records silence.
4. Wait for READY. Disconnect the sender and replay the take with DECK off. The existing sampler combines left and right into mono. Opposite-polarity material can cancel. These banks live in RAM and are lost at power-off.

A failed replacement retains the previous bank. Bluetooth and USB deliver frames after the local mixer, so recovery and newly published takes can be heard from the next block. USB can start with the monitor muted. A bounded startup wait allows the playback queue to fill. A missed downbeat or an interrupted stream invalidates the take. Reconnect and arm again.

SOUND works before the first take: tap EDIT once. Double EDIT or EDIT + FX opens the clip, or opens Capture during WAIT, REC or when empty. After a receiver interruption, explicitly arm a new take.

## Mix with Bluetooth

If LIST, MAP or MIXER shows DECK BT 100 and local audio disappears, go to LIST → SAMPLE → REC and turn K4 to OFF.

K4 BT FADE controls the balance from the Capture screen. OFF restores the ordinary mix. LOCAL includes the local instruments, Vocal, SAMPLE and network audio. BT is the Bluetooth receiver. The gain changes over up to 64 frames. Moving K4 changes the mix sent to listeners without changing the selected input to the sampler. With no Bluetooth signal, moving fully to BT silences the FM side.

USB playback monitoring is added after the USB recording send. The existing MIX, SYNTH, RADIO and SILENT routes select what the computer records. They are independent of the Capture input and BT FADE. SYNTH stays dry. RADIO follows the external strip balance. For isolated USB tests, use a separate host output and avoid routing the recording back to the FM-1.

## Three independent deck tests

- **Bluetooth, no PC app:** pair the phone as a Bluetooth audio input and
  keep USB playback muted. With a local groove and two distinguishable
  sounds, open LIST → SAMPLE → REC once without arming a take. Test K4
  OFF, mid-point, BT 100, then OFF. With no incoming Bluetooth audio, BT
  100 is intentionally silent. This is LOCAL × Bluetooth, not Radio × BT.
- **USB MIDI, no audio feedback:** in GLO → Advanced → USB Audio, leave
  USB playback muted, arm with K3 clockwise and inspect CC20 on channel
  16 in a MIDI monitor while moving K1. K1 must not move local USB gain.
  K3 counterclockwise disarms. With the FM-1 independently powered, cable
  loss locks K1; reconnect does not rearm. No MDJ/FM Sampler needed for
  this control test; their real audio/remote mapping is not verified.
- **Radio A/B on the Windows host:** follow the [Radio A/B lab guide](../../labs/radio-ab/README.md).
  Each decoder owns its own stream and gain; the FM-1 receives one
  stereo USB playback feed. Begin muted at low physical volume, never
  monitor the same USB input back to it, and do not run Remote DSP on
  the same output. In the center, stopping A must not stop B or the
  local groove. This does not add two independently controllable native
  radio strips.

## Bench

Run `make device-kit`. Extract the archive and work in a copy of device-template.csv. Check the same gesture with transport stopped and running. Record signal level, device revision, source rate, firmware hash and actual latency. Test a reconnect during replacement with known positive and negative tones. Keep the earlier take available until READY. Physical RF dropout, USB feedback, stack headroom and clicks with live inserts require device measurements.
