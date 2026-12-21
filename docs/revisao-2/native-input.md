# FM-1 native SAMPLE input and DECK

This development image belongs to [PR 41](https://github.com/mdmarinato/MDMA/pull/41). Check [the development hash](../../firmware/development.sha256) before testing. The public beta has different controls.

## Record a take

1. Back up your cities. Use disposable audio and start with the monitor low. For Bluetooth, pair a phone in receiver mode first. For USB, send audio from the host and disable DAW input monitoring to avoid feedback. For Radio or UDP, start the stream.
2. In LIST select SAMPLE and press REC to open Capture. SELECT chooses CHOP or LOOP. K1 selects RADIO / UDP, BLUETOOTH or USB. Choosing a source does not pair or connect it.
3. Press REC. Confirm replacement only with disposable material. An armed LOOP can wait for the downbeat. K1 locks during the take. OCT− cancels. A valid stream of zeros records silence.
4. Wait for READY. Disconnect the sender and replay the take with DECK off. The existing sampler combines left and right into mono. Opposite-polarity material can cancel. These banks live in RAM and are lost at power-off.

A failed replacement retains the previous bank. Bluetooth and USB deliver frames after the local mixer, so recovery and newly published takes can be heard from the next block. USB can start with the monitor muted. A bounded startup wait allows the playback queue to fill. A missed downbeat or an interrupted stream invalidates the take. Reconnect and arm again.

SOUND works before the first take. Check Help for the active controls. During WAIT or REC, EDIT returns to Capture. After a receiver interruption, explicitly arm a new take.

## Mix with Bluetooth

If LIST, MAP or MIXER shows DECK BT 100 and local audio disappears, go to LIST → SAMPLE → REC and turn K2 to OFF.

K2 controls the balance from the Capture screen. OFF restores the ordinary mix. FM includes the local instruments, SAMPLE and network audio. BT is the Bluetooth receiver. The gain changes over up to 64 frames. Moving K2 changes the mix sent to listeners without changing the selected input to the sampler. With no Bluetooth signal, moving fully to BT silences the FM side.

USB playback monitoring is added after the USB recording send. The existing MIX, SYNTH, RADIO and SILENT routes select what the computer records. They are independent of K1. SYNTH stays dry. RADIO follows the external strip balance. For isolated USB tests, use a separate host output and avoid routing the recording back to the FM-1.

## Bench

Run `make device-kit`. Extract the archive and work in a copy of device-template.csv. Check the same gesture with transport stopped and running. Record signal level, device revision, source rate, firmware hash and actual latency. Test a reconnect during replacement with known positive and negative tones. Keep the earlier take available until READY. Physical RF dropout, USB feedback, stack headroom and clicks with live inserts require device measurements.
