# FM-1 device checklist

## MDMA 1.3.0

- [ ] Record the device version, revision, USB data connection and recovery plan. Verify backups before any authorized physical test.
- [ ] Verify the [generated image digest](../firmware/release.sha256), audio, controls, storage, MIDI and rollback.

## MDMA 1.2.9

- [ ] Check both companion links on the FM-1 Hub and repeat the device checklist with the verified 1.2.9 package.

## MDMA 1.2.8

- [ ] On the verified 1.2.8 package, repeat the 1.2.7 checklist below using the 1.2.8 companions. Confirm keyboard step navigation and the visibility of drum lanes with a backed-up test city.

## MDMA 1.2.7

- [ ] With the six synth layers active and playback running, generate cities until eight are present. Generation stops playback for a quiet city change; verify the newest city is selected and the cap is enforced. Re-enable the mix between generations if desired. Stop playback, SAVE → MAIN SAVE → ALL CITIES, confirm with OCT+ twice, wait for SAVED AND VERIFIED, then reboot and confirm eight cities. Use expendable data or a verified backup.
- [ ] In LIST, MAP and MIXER, tap OP11 to mute all; select each of the six individual layer keys and verify only that layer becomes active. Confirm the next OP11 mutes it and the following tap recalls it. Vocal/Sample remain muted until explicit recall. Repeat with eight cities, low volume and no external clock.

- [ ] In MIX.MENU, enter each tool and use OCT− to return to its row. Cycle all eight meters in SCOPE while the full mix trace continues. Store and recall A/B with distinct Vocal/Sample controls and verify no retriggers.
- [ ] Turn ALGORITHM in Layer Mixer, EQ and FX through all eight strips. Verify it never changes a session playback mode.
- [ ] Set different Release, BPM and Swing in two cities. Switch during playback, then save and reload. Verify the new tempo starts on the downbeat; repeat under external MIDI clock.

- [ ] Check the eight LIST strips in ARP, full ENV and SEQ. Hold SEQ and turn SELECT across both session strips.
- [ ] Play held chords on Vocal during LOOP and BEAT. Verify the loop restarts on release and beat hits return.
- [ ] Try Sample ARP with short and bar takes at different pitches. Check playback after release and verify the take is intact.
- [ ] Inspect Advanced → Maintenance → Factory Reset. Cancel with OCT− and verify the saves remain intact.

Operator approved for release. Use this checklist for repeat testing. [Verify the package](install.md) and [back up your cities](backup.md) before testing. Use disposable material, keep MASTER low and record the hardware revision and SHA-256. Stop on a crash, lost take, stuck control or unexpected gain change. Preserve the last good backup.

- [ ] From LIST, check PLAY with empty SAMPLE at low volume. The drums can start. Check that EDIT and EDIT + FX open the editor or Capture. Check that hold FX + SELECT still offers SOUND. In Capture, SELECT changes format and ALGORITHM changes style. Check four EDIT rows and ARP K4 gate on Vocal and Sample. With a playing Vocal and Sample, tap OP11 twice with the cursor on Drums, Bass, and the session strips. Repeat in drum SEQ and ARP: the mix returns and drum lane mutes stay put. With only Drums on, tap PLAY: both should stop, and the next tap starts both without toggling Vocal or Sample.
- [ ] On VOCAL and SAMPLE, test ENV and LFO separately. Compare LCD, Help and Reader. Restore ENV to 0 / 0 / 127 / 0 and LFO depth to zero. Turn attack down during a long attack, wait and raise depth one step. Listen for a sudden level drop. Switch cities and back.
- [ ] Use the [grouped bench](revisao-2/bancada-unica.md) for T09 and T10. Interrupt a replacement in WAIT, early and late in REC and at READY. Check for a complete take, correct speech and local control. Repeat with Bluetooth, USB and Radio separately.
- [ ] Start with DAW input monitoring disabled and K4 at OFF. Test the Bluetooth balance and return to OFF. Check [LINK](rc/deck-link.md) first with a MIDI monitor, then with each available destination. Report missing equipment as untested.
- [ ] Test main backup and restore on a spare set. Check that the separate city backup remains intact. Confirm that session audio, phrases and modulation do not return after power-off.

## General device checks

- [ ] Start with MASTER low. Check “MDMA. Make music, not projects.” and listen separately for a click before the first syllable. Try a control to interrupt the intro.
- [ ] Check Silent Startup and set Idle Time to one minute. Stop audio, turn wireless off, disconnect USB playback and wait for the save hint to clear. Reboot. Check the silent animation, the logo and the first GLO press. Restore the desired options.
- [ ] Try all three skins and compare the step strip during playback. Check the Radio Hub's color and the selected city. Record any late blocks in System.
- [ ] Enter HELLO WORLD on Vocal. Play a key, loop, try BEAT and return to PUNCH. Test the Sample clip, reverse, Lorenz and both pattern modes. Confirm the session audio and text clear on reboot.
- [ ] In LIST, scroll past SPARKS. Select EMPTY SAMPLE and press REC. Verify Capture opens, K3 changes input, OCT− returns to SAMPLE and a completed clip shows the matching MIX, FX and EQ footer. In CHOP SEQ, verify FREE and DERIVE hide the step grid and USER enables all four controls.
- [ ] With Radio playing, hold PLAY and tap HOME from LIST and an Advanced page. The groove and current page must not change. Confirm the same source resumes. SAVE should ask for a pause during streaming but accept it after pause, without clearing a finished clip. Reset Cities stops Sample and Vocal without stopping Radio. Test Factory Reset with an expendable project while local audio is active: SEL must stop audio before erasing, without another confirmation.
- [ ] Open Advanced → Battery on battery power, then connect a data-capable USB cable to a computer and disconnect it. Repeat separately with a wall charger. Verify the status transitions on the physical unit. The displayed percent is an estimate and should not be compared to a calibrated fuel gauge.
- [ ] Verify MIDI Monitor with an external clock, cable removal and a released note. Check the [mobile mirror](accessibility.md) with a real adapter.

- [ ] Use START SAVER with automatic activation disabled. Check wake-up and repeat with the one-minute timer. Change skin, clock and swing, wait for the save to finish, reboot and visit three cities.
- [ ] Select VOCAL in LIST and press SEQ. In PUNCH or LOOP the grid is read-only; choose BEAT and edit with OCT+ or white keys. Verify its word triggers and that SEQ still pastes while typing.
- [ ] Play a Sample and a Vocal phrase, then reset Current City. Verify the Sample row disappears and only the current city returns to its defaults. Repeat Reset All Cities and verify the factory city list. Radio should be unaffected. On a backed-up test unit, verify Factory Reset cancellation and confirmed erase of MDMA user data, restart to defaults, and unchanged firmware identity.
- [ ] Copy a two-word draft with FX, switch cities, paste with SEQ and apply with SEL. Verify manual speech over BEAT and distinct city settings. Compare Sample and Vocal meters with the actual audio.
- [ ] Record separate FX values for two scenes, start WALK and listen across a bar. Monitor for late blocks. Clear the overrides with ENV.
- [ ] Hold GLO and tap HOME, FX or SEL. Confirm each chord opens the Radio, Wi-Fi or Bluetooth detail without enabling the service. Verify GLO tap, double-tap and hold still work.
- [ ] Play Radio over a groove. Sweep KNOB1 from full down to zero and back, then search on the FM-1. Check the result count, cancel, choose a result, and confirm audio continues while browsing.
- [ ] Choose Light, Dark and Custom Wallpaper in each skin. Upload two different photos in the Hub. Verify Wallpaper and Screensaver independently. Clear each without affecting the other, then reboot after saving the choices. Photos intentionally clear at restart.
- [ ] Open MAP and confirm Vocal is visible and Sample only appears after recording. Make a take in the matching 1.2.7 Live Visual: verify the initial MAP snapshot, Sample and Vocal entries, and subsequent knob or scene changes. With audio selected, make a short hit after silence and inspect the optional cue. Check the actual video/audio offset on the computer.
- [ ] Try the first Radio command using OCT+ immediately after connecting. Record a [Live Visual](live.md) take and check marker timing, USB audio and protected screens.

## Wireless and performance

[Tagged beta hardware notes](https://github.com/mdmarinato/MDMA/blob/631b4bc4e947cc3ea88745d1c241439ee144cd0a/docs/hardware.md)

Use [the matching firmware digest](../firmware/release.sha256), a [backup](backup.md) and a copy of a set. Start with the [instrument review](release-review.md). Record the hardware revision, firmware digest and any failure. Remove personal data from reports.

A full pass on the numbered package is still unconfirmed. See the [software checks](qualification.md) for test coverage. The separate [archived checklist](https://github.com/mdmarinato/MDMA/blob/f4600c1ff6d4d15b9d20ac9c9f1c2f13e5738cf8/docs/hardware.md) applies to 0.8.6-rc1.

- [ ] Start with a spare project, MASTER low and no USB accessories. Join a private Wi-Fi network and choose **OPEN RADIO**. Verify it opens Radio directly with the URL and six-digit code. OCT- returns to Wi-Fi without stopping audio. Open it again and press ENV to stop. Confirm the UDP audio option is separate.
- [ ] Recheck the crashes reported on RC5 and RC7. Play a local WAV for two minutes. Repeat with FIP, Nightride and FIP Electro one at a time, then with a groove and changes of city. If RADIO POWER CHECK FAILED appears, stop and record which service was starting. If the FM-1 restarts, record the last action, time to failure and all lines on the red screen. Hide codes and network details. Stop the test after a crash.
- [ ] Test [Reader and Big Screen](accessibility.md) separately before trying them with MIDI and recording. Verify protected pages, speech focus, zoom, cable removal and playback continuity.
- [ ] Check the display after cold boot on both early and newer FM-1 units. Verify red, green, blue, brightness and readability on all three skins.
- [ ] Recheck the two resets reported with RC2. Join Wi-Fi, start a groove, rotate through the network name keyboard without saving, cancel, visit MIDI Learn and the other sections. Repeat with Radio active. If a red screen appears, record the page, action, firmware version and fault coordinates. Hide network names and codes.
- [ ] Open [Radio](advanced.md#radio) while the login is active. Verify it shows the same session. Test the help buttons, station changes from the FM-1 and USB capture. Check ENV shutdown, wrong code rejection, reconnection, silence after stopping, and recovery from a dropped connection.
- [ ] Tap GLO once for Global, twice quickly for Advanced and hold for Help. Check dim button lighting in a dark room, brighter active controls, OCT presses, FX and EQ, PLAY with only one melodic layer, scene and layer keys in all three skins.
- [ ] Select Bass in Mixer and open FX and EQ. Check LAYER BASS in the list and BASS + MIX for Meters. Change the layer in Meters, return to Mixer and check the new selection.
- [ ] Double-tap FX from LIST and confirm Mixer, FX, EQ, Sampler, Sound, Tempo and Meters are in TOOLS. Verify short FX, held FX, GLO+FX and Sample/Vocal shortcuts still work. Confirm the city name has a strike in GLO and global Advanced pages, but not in TOOLS. Check that HOLD / ALIEN in TOOLS → Sound affect only the active city, and that BPM Release, City BPM and Swing are all independent by city and edited only in TOOLS → Tempo.
- [ ] Check the session Bluetooth list and 60-second timeout. Confirm that an active connection ends pairing and a power cycle clears the list.
- [ ] Confirm the [package checksum and device ID](install.md). Boot normally. Check all three skins in GLO → Skin. Confirm that holding REC in LIST does not change the skin or start a take.
- [ ] In LIST, MAP and MIXER, tap ENV with a free route and again with an active route. Verify the ENV label and unchanged sound. Hold ENV to mute, release and check the previous mix.
- [ ] Start a groove and make a temporary edit on a spare project. Open GLO, highlight ADVANCED, press SEL once and check that the row stays put. Press OCT+, turn SELECT and press OCT+ again. Check the title, help, color and current skin.
- [ ] Visit each [section](advanced.md#sections) in all three skins. Back out with OCT- to the highlighted row, then OCT- to GLO. Try HOME from inside a section. Check the city, tempo, unsaved edit, clock continuity and USB connection. Record any dropout, restart, prompt or change of skin.
- [ ] Play all six layers. Switch cities and scenes on the beat. Check ARP and the four manual scene keys.
- [ ] Hold GLO and release on each page. Tap GLO for settings. Confirm MAP can freeze visually while the sound moves.
- [ ] In LIST, MAP and MIXER hold FX and turn all four LIVE MASTER FX knobs with all eight layers sounding, including Sample and Vocal. Release FX and confirm the dry settings return. Verify short FX, double FX, FX + SELECT, and EDIT still keep their separate functions. Repeat with Radio and watch System audio peak time and late blocks.
- [ ] Record CHOP from Radio or a WAV. In Sampler press EDIT to see the waveform and TONE curve. Verify trim, MIDI channel 7 one-shots and that FREE/DERIVE remain read-only. Choose LOOP with ALGORITHM on CAPTURE, record at 120 BPM and 60 BPM, and confirm one full bar starts on the downbeat while the transport is running. Test cancellation and capture with the transport stopped. Change Radio volume, then stop Radio and turn off Wi-Fi. The Sample level and clip playback must remain unchanged.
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
