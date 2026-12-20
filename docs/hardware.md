# FM-1 device checklist

Test [0.8.6-rc10](../downloads/v0.8.6-rc10/README.md) with this checklist. For the 0.8.6-rc1 download, use the [archived checklist](https://github.com/mdmarinato/MDMA/blob/f4600c1ff6d4d15b9d20ac9c9f1c2f13e5738cf8/docs/hardware.md). The steps here cover the unified development build.

Start with the [candidate review](release-review.md). Also repeat the instrument checks below. Record device ID, firmware digest and any failure, with personal data removed.

The final firmware still needs a physical pass. [RC1 software results](qualification.md) cover only that earlier package. Keep a [backup](backup.md) and test with a copy of a set.

- [ ] Start with a spare project, MASTER low and no USB accessories. Join a private Wi-Fi network and open **OPEN RADIO LOGIN**. Verify the pop-up shows a browser URL and a six-digit code. OCT- should leave it running. Open it again and press ENV to stop. Confirm the UDP audio option is separate.
- [ ] Recheck the crashes reported on RC5 and RC7. Play a local WAV for two minutes. Repeat with FIP, Nightride and FIP Electro one at a time, then with a groove and changes of city. If RADIO POWER CHECK FAILED appears, stop and record which service was starting. If the FM-1 restarts, record the last action, time to failure and all lines on the red screen. Hide codes and network details. Stop the test after a crash.
- [ ] Test [Reader and Big Screen](accessibility.md) separately before trying them with MIDI and recording. Verify protected pages, speech focus, zoom, cable removal and playback continuity.
- [ ] Check the display after cold boot on both early and newer FM-1 units. Verify red, green, blue, brightness and readability on both skins.
- [ ] Recheck the two resets reported with RC2. Join Wi-Fi, start a groove, rotate through the network name keyboard without saving, cancel, visit MIDI Learn and the other sections. Repeat with Radio active. If a red screen appears, record the page, action, firmware version and fault coordinates. Hide network names and codes.
- [ ] Open [Radio](advanced.md#radio) while the login is active. Verify it shows the same session. Test the help buttons, station changes from the FM-1 and USB capture. Check ENV shutdown, wrong code rejection, reconnection, silence after stopping, and recovery from a dropped connection.
- [ ] Tap GLO once for Global, twice quickly for Advanced and hold for Help. Check dim button lighting in a dark room, brighter active controls, OCT presses, FX and EQ, PLAY with only one melodic layer, scene and layer keys in both skins.
- [ ] Select Bass in Mixer and open FX and EQ. Check LAYER BASS in the list and BASS + MIX for Meters. Change the layer in Meters, return to Mixer and check the new selection.
- [ ] Check ALGORITHM on the Advanced list, in every section, in MIDI Learn and on the two corresponding GLO rows, including cancellation of a queued change. Verify SELECT still changes layers where applicable.
- [ ] Check the session Bluetooth list and 60-second timeout. Confirm that an active connection ends pairing and a power cycle clears the list.
- [ ] Confirm the [package checksum and device ID](install.md). Boot normally. Check both skins by holding REC in LIST.
- [ ] In LIST, MAP and MIXER, tap ENV with a free route and again with an active route. Verify the ENV label and unchanged sound. Hold ENV to mute, release and check the previous mix.
- [ ] Start a groove and make a temporary edit on a spare project. Open GLO, highlight ADVANCED, press SEL once and check that the row stays put. Press OCT+, turn SELECT and press OCT+ again. Check the title, help, color and current skin.
- [ ] Visit each [section](advanced.md#sections) in both skins. Back out with OCT- to the highlighted row, then OCT- to GLO. Try HOME from inside a section. Check the city, tempo, unsaved edit, clock continuity and USB connection. Record any dropout, restart, prompt or change of skin.
- [ ] Play all six layers. Switch cities and scenes on the beat. Check ARP and the four manual scene keys.
- [ ] Hold GLO and release on each page. Tap GLO for settings. Confirm MAP can freeze visually while the sound moves.
- [ ] In LIST, MAP and MIXER try EDIT, FX, ENV and LFO, then hold EDIT while turning all four controls. Check the return to the previous mix.
- [ ] With drums off, generate and audition a rhythm in SEQ. Wait two bars, cancel and check silence. Repeat with external MIDI clock and Start.
- [ ] Arm MIDI LEARN from GLO and again from Advanced. Cancel with OCT-, then assign a controller, move it and clear it with ENV. Confirm the previous menu on return.
- [ ] Set the USB monitor to zero and turn off host monitoring. Test 44.1 kHz playback and both capture rates. Check left and right channels, no playback echo in the recording, cable reconnect and continued MIDI clock.
- [ ] Test Bluetooth enable, pairing, timeout, reconnect, audio at both input rates and disable. Listen to the synth while the source starts and stops. Check the same functions after a cold boot.
- [ ] Test Wi-Fi separately on a private 2.4 GHz network. Check scanning, manual entry, cancellation, failed credentials, address assignment, reconnect and removal. Check [local playback](advanced.md#connecting-external-audio) with one sender, a two-second pause and another sender. Verify silence on stop. Record no private details.
- [ ] Adjust Mixer, FX, EQ and Dynamics. Compare the same parameters on stage or in Studio. Verify the layer and master meters while switching layers and after silence.
- [ ] In MIXER, open the tools menu with SEL. Check OCT- returns and OCT+ selects. Enter SYSTEM from GLO with OCT+ and verify SEL cannot open it.
- [ ] In LIST, record a take and cancel with OCT-. Repeat with REC. Keep a third take with OCT+, verify playback, then undo. Check the audio output and late block count during a full set.
- [ ] Test USB backup and restore on a spare project. Save all cities, wait for verification, then restart and compare the set.
- [ ] Verify safe boot and the [documented recovery paths](install.md#recovery) on a test unit.
