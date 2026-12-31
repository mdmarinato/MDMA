# Release history

## 1.3.0 · Stock FM-1 firmware and performance cockpit

- Bring City Designer, Live Visual, browser rendering, projection and the device radio link together in the [performance cockpit](docs/performance-cockpit.html). Add bounded manual cue exports and separate audio consent for each recording.
- Keep native radio experiments separate. The decoder limits resynchronization work and preserves split MP3 headers. Live station, time, TLS, RF and coexistence checks remain open.
- Add isolated leader and follower workflows with LittleSeed. The host bridge requests Stop on shutdown. Experimental profiles provide 24 PPQN and local mixer CC7, with no change to the stock role.
- Offer the [complete stock firmware](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/mdma-1.3.0.fwsc) and [corresponding source](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/MDMA-1.3.0-source.zip) alongside the [optional updaters](downloads/v1.3.0/README.md). The 18 changed bytes from 1.2.9 cover the identifier and checksums. The stock audio engine and loader remain unchanged. See the [AC79 scope](firmware/notices/ac79-distribution.md).

## 1.2.9 · Hub download repair

- Link both browser companions to verified published copies and retain the previous audio engine.

## 1.2.8 · Browser companion updates

- Keep drum lanes visible, support keyboard navigation and remove stale version labels. The FM-1 package updates its release identifier. Physical validation remains pending.

## 1.2.7 · Stage layer reactivation and city selection

- OP11 continues to mute and recall the mix. After OP11 OFF, individual nonzero-volume stage keys can restart their own synth layer in LIST, MAP and MIXER; Vocal and Sample remain muted until explicit recall. Drum SEQ, ARP and external clock behavior are preserved.
- A background autosave no longer blocks selecting a newly generated city. Explicit saves still block selection while writing; generated cities still require verified persistence.
- Added host regression coverage for the two separate defects.

## 1.2.6 · MIDI recovery, backup feedback and companion tools

- USB MIDI: preserve transport substeps through session loss for an explicit Continue. Start and a change of clock source still reset; incoming clocks alone do not restart playback.
- FM Reader: CREATE and REPLACE CITY BACKUP state that Sample and Vocal are not saved. In Tempo, announce only the adjusted K1–K3 control and value; WHERE still reads the full panel.
- City Designer keeps the selected preset during redraw and does not switch to another MIDI route after disconnect.
- Live Visual ends the current take cleanly if MIDI disappears immediately after recording starts.
- Build evidence binds linked symbols and memory reports to the firmware digest. New host and emulator fixtures cover timing, encoder, city and storage contracts. The FFT experiment remains host-only; production retains Goertzel.

## 1.2.5 · Transport, mixer and tempo by city

- OP11 toggles the mix from LIST, SEQ and ARP without overwriting drum lane mutes. PLAY/STOP controls Drums and Bass as a pair. Vocal and Sample display ON/OFF in LIST.
- MIX.MENU uses OCT− to return to the same row. LEVELS, the Scope strip meter and Mix A/B cover all eight strips. Layer Mixer, EQ and FX can use ALGORITHM to select a strip without changing playback modes.
- TOOLS → Tempo orders BPM Release, City BPM and Swing. All three follow the city without changing the save format. A queued city adopts its tempo and swing at the downbeat; an external clock keeps control.

## 1.2.3 · Session editing and gate

- Vocal and Sample EDIT show four numbered knobs, values and bars. ARP K4 controls gate from 5% to 95%. Direct hits retain their natural duration.
- Capture separates format (SELECT) and style (ALGORITHM). FX opened from Sample returns with FX or OCT−.
- SEQ navigation continues through Vocal and Sample. Dynamics identifies the shared ducking effect.

## 1.2.0 · Session layers and live arpeggiation

- ENV and LFO retain the previously selected knob bank rather than returning to each other.
- A single EDIT tap opens the focused Vocal or Sample editor. FX + SELECT retains direct access to SOUND. ARP plays Vocal words and pitched short or bar Sample hits by default, including during playback. An empty or recording Sample still requires a finished take.
- ARP, full ENV and SEQ use the eight LIST strips. Hold SEQ and turn SELECT to change strips without editing steps.
- Factory Reset is now the final item under Advanced → Maintenance. Global keeps city resets separate from device erasure.
- LIST aligns all eight state labels and VU bars, uses ON/OFF for both session strips, and removes the duplicate context labels. An empty Sample stays OFF, with capture details in its editor.
- Vocal and Sample share PUNCH, LOOP and BEAT controls. Sample supports single-pass playback of short and bar takes, repeated playback and pattern gates; capture length remains separate.
- Sample and Vocal LFO banks have four independent amplitude slots A–D, common DEPTH/RATE knob positions, and no accidental playback-mode changes. Neutral parameters preserve the legacy signal path.
- [Validation checkpoint](docs/rc/1.2.0-layer-unification.md). Physical FM-1 checks remain open.

## 1.0.0 · FM-1

- [Install and verify](docs/install.md) the numbered build. Keep a backup of your original cities.
- EDIT opens SOUND. Double EDIT or EDIT + FX opens the editor. ALGORITHM selects the next Sample format without altering the current take.
- Use separate envelopes and tremolo on Vocal and Sample, and route LINK through the optional [MIDI adapter](docs/rc/deck-link.md). See [qualification](docs/qualification.md) for hardware limits.

## 1.0.0-rc9 · Integration

- In LIST, select VOCAL or SAMPLE and use ENV for ADSR or LFO for tremolo. FX + SELECT, Help and Reader expose the same controls. Each city keeps independent settings for this session.
- Translate LINK gestures to FM Sampler or MDJ through an optional [host adapter](docs/rc/deck-link.md). Device tests remain open.
- [RC9 checks and rollback](docs/rc/1.0.0-rc9.md) · [RC8 navigation](docs/rc/1.0.0-rc8.md)

## 0.9.9 · Beta

[Panel guide](docs/screens.md) · [Software checks](docs/qualification.md) · [Hardware checklist](docs/hardware.md)

- Use SELECT across eight layers in LIST, MAP and MIXER. HOME keeps focus. MIX uses the same four controls throughout. ENV opens SOUND for VOCAL and SAMPLE.
- Restore a deleted custom recipe from a return point when a slot is available. Respect AUTO tempo release when SAVE interrupts a sweep.
- Warn about session audio before resetting cities. Match Hub links to the beta companions.

### Panel follow-up

- Show an OCT+ hint after SEL in the Advanced and Tools lists. Match the Sampler state to LIST, show offline Radio instructions before pairing and announce the selected Vocal or Sample knob bank in Reader.

- Group Dynamics with Performance, Battery with Diagnostics and MIDI Learn with the Global shortcuts. Split TOOLS into City Controls, Layer Mix and Capture and Meters.

- Show EMPTY or LOOP consistently in the mixer and prevent ALGORITHM from changing a hidden pattern during capture, with an empty slot or on a bar loop.
- Match Help to the selected knob bank, playback mode and menu depth. Show Radio pause and resume on PLAY + HOME.

- Cycle MIX, FX and EQ on Sample and Vocal without leaving LIST. Use PLAY + HOME to pause and resume the same paired browser Radio source from any page.
- A confirmed Factory Reset stops sources before erasing MDMA-owned records. SAVE stops local playback without clearing the session clip, waits for active Radio to pause and leaves City resets independent from Radio.

- Move HOLD / ALIEN for Bass and Lead to TOOLS → Sound. Each city keeps its own modes. Group the saver preview with Saver Style and show Silent Startup as a checkbox.
- Show all eight layers together on LIST, with Vocal and Sample modes beside their states. Mixer, EQ, FX and Meters follow the same order. An EMPTY Sample opens Radio directly. Both layers use shared footer cards and display playback modes separately from on/off status.
- Open the actual Radio screen from Wi-Fi, using one pairing screen and one session. Let a detected USB host identify external power when the internal charger flags do not report it. Do not infer charging from a USB connection.
- Show the Sample pattern grid only in USER. KNOB1–4 set hit, slice, pitch and level; FREE and DERIVE show their gate behavior without exposing step edits.
- Add centered LOW EQ and HIGH EQ to the LOOP editor, using the existing Sample insert without changing its default sound.

### Live Visual

- Add Vocal and recorded Sample to MAP, using the same strip controls as the instrument.
- Record a MAP snapshot and subsequent parameter changes over USB MIDI with the instrument audio-frame clock. The matching Live Visual exports the track in JSON and suggests an optional transient cue without shifting audio. Existing video, audio and CSV capture remain available.

## 0.9.8-final · private hardware candidate

- Open the respective pattern with SEQ from a selected Sample or Vocal row. CHOP retains its existing modes; Vocal BEAT now has its own editable, per-city 16-step word pattern.
- Reset Current City restores just that city; Reset All Cities restores the three factory cities. Both stop the session clip without changing global settings. Factory Reset is a separate, explicitly confirmed erase of MDMA-owned user records.
- Retain the simplified Sample capture, independent Radio and Sample levels, and separate Hub Wallpaper, Screensaver and Backup panels.
- Add Advanced → Battery with estimated percent and read-only power and charger status.

## 0.9.6 · test build

[Download and test](downloads/v0.9.6/README.md) · [Device checklist](docs/hardware.md)

- Added a local formant voice, spoken startup and a session Vocal layer with editable phrases, note triggers, loop and beat timing.
- Added Fractal alongside Prisma and Classic, refreshed all city colors and the browser tools, and aligned the transport with a shared 16-step strip.
- Added a moving bitmap and persistent display settings, including Silent Startup. City and export formats stay unchanged.

### Current hardware candidate

The newer candidate is distributed separately for device testing. The numbered archive above is unchanged until it is validated.

- Double-tap FX for TOOLS; keep global preferences separate from the city sound and mix. BPM Release and Swing are shared, with controls only in Tempo.
- Hold FX for LIVE MASTER FX across the eight layers, including Sample and Vocal. Releasing FX restores the mix. EDIT no longer opens the live gesture.
- CHOP keeps the original 0.37-second capture and adds MIDI one-shots, a waveform and TONE response. LOOP captures one 4/4 bar. FREE and DERIVE show the step grid without allowing manual edits.
- Add the native Radio volume, meter and search. Return station results without waiting for streaming to stop. Align the Hub, device help and user guides with the new controls.
- Separate Sample playback and level from the Radio input. Show Sample in LIST only after capture. Keep recording format in CAPTURE and grain or Lorenz playback in SOUND.
- Split Hub Wallpaper, Screensaver and City Backup into separate panels. Keep image uploads independent, and distinguish GLO Workflow from Advanced Performance.

## 0.9.5 · frozen test checkpoint

[Archived test build](downloads/v0.9.5/README.md) includes Sample editing, Lorenz modulation, automatic and manual patterns, Scenes, MIDI Monitor, mobile display support and Hub backgrounds. Stable 0.8.5 remains published.

## 0.9.2 · 2026-12-21

[Release notes and credits](downloads/v0.9.2/README.md) · [Install](docs/install.md) · [Software checks](docs/qualification.md)

- Double-tap GLO for Advanced while the instrument keeps playing. Prisma and Classic show short ENV, ADV, BT and USB headings. Menus and Reader keep the full names.
- Mix a Bluetooth receiver, Wi-Fi Radio or USB playback with the synth. Choose MIX, SYNTH, RADIO or SILENT for USB recording. Bluetooth and Wi-Fi use the same radio and run separately.
- Play a local file or a stream from the paired Radio page. The station list includes Nightride, FIP and FIP Electro. Close the session with ENV.
- Use Reader or Big Screen v2 over USB MIDI. Private wireless screens are excluded from mirroring.
- Bundle City Designer 0.9.2 with the firmware. [Back up projects](docs/backup.md) before saving older cities in MGR7. The [device checklist](docs/hardware.md) tracks checks still to be confirmed on the final file.

## 0.8.6-rc11 · hardware testing

- Show ENV and ADV in the upper-left LCD header. Keep full names in the menus and Reader. [Download RC11 and test the headings](downloads/v0.8.6-rc11/README.md).

## 0.8.6-rc10 · hardware testing

- Shorten the large audio headers to BT and USB. Keep the full menu and card labels, font sizes, controls and Bluetooth states.
- Include Prisma lettering in text collision checks and test the space reserved for the playback indicator. [Download RC10 and check the display](downloads/v0.8.6-rc10/README.md).

## 0.8.6-rc9 · hardware testing

- Remove the failed Full Radio preset and footer link. Keep Nightride, FIP and FIP Electro in the same order as the FM-1 controls.
- Place the splash credit and motto beside the logo. Number alternate streams with the same name and keep repeated searches free of duplicate addresses.
- Exercise search, local stereo playback and stop in the offline browser test. [Download RC9 and follow the test plan](downloads/v0.8.6-rc9/README.md).

## 0.8.6-rc8 · hardware testing

- Check the stock FM-1 supply settings before starting Wi-Fi or Bluetooth. Skip periodic redraws of unchanged Wi-Fi and Radio pages. The RC5 and RC7 playback crashes still need a device retest.
- Double-tap GLO to open Advanced. Keep single tap for Global and hold for Help. Light the printed buttons and show playback with any layer active.
- Identify the shared Mixer, FX and EQ layer and show the layer plus mix in Meters.
- Label the shared browser login and the separate UDP input. Add contextual help and a GitHub link to the player. Use FIP Electro as the third preset while Full Radio returns a web page.
- [Download RC8 and follow the test plan](downloads/v0.8.6-rc8/README.md). Stable 0.8.5 and the project format stay unchanged.

## 0.8.6-rc7 · archived

- Open a local browser login from Wi-Fi or Radio. Show one address and code. Keep direct UDP audio in a separate row. The local page uses the boot artwork, active skin and city accent.
- Limit pending TCP input to a station batch and process it after the Wi-Fi receive callbacks return. Bound browser audio buffering. Defer automatic saves while receiving network audio. Expand the red screen with exception registers and execution traces. The RC5 crash needs a physical retest.
- Switch cities with ALGORITHM and PRESETS in the Advanced list, its sections and MIDI Learn. Keep editable Global settings on ALGORITHM.
- Include [FM-1 Reader and Big Screen](docs/accessibility.md) from the internal RC6 build. Keep private wireless pages out of USB mirroring and speech.
- Keep the existing project format and stable 0.8.5. [Download RC7](downloads/v0.8.6-rc7/README.md).

## 0.8.6-rc5 · archived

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
