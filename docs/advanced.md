# Advanced inside the instrument

[MDMA 1.3.0](https://github.com/mdmarinato/MDMA/releases/tag/v1.3.0) · [Changes](../CHANGELOG.md) · [City Designer in the cockpit ZIP](https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/MDMA-Performance-1.3.0.zip) · [Verification](qualification.md)

The current firmware's built-in Hub may still link to older companion assets whose Releases have been removed. If a Hub download is unavailable, use the matching tools and checksums in [installation and recovery](install.md#verify-city-designer).

[Sampler, granular, Scenes and Wi-Fi backups](creative-tools.md) · [Favorites and automatic retries](stations.md).

**[Earlier 0.9.6 test](../downloads/v0.9.6/README.md).** The [RC1 archive](#rc1-archive) uses different controls. The earlier 0.8.5 firmware has no Advanced menu.

1. From LIST or Global, double-tap **GLO** to open Advanced. Hold **GLO** for half a second for contextual help and release to return. Alternatively, tap **GLO** once, turn **SELECT** to **ADVANCED** and press **OCT+**. For per-city tools, double-tap **FX** to open **TOOLS** instead. A struck-through city name indicates global scope; PRESETS can still change the active city and its colors.
2. Turn **SELECT** to highlight a section. Press **OCT+** to open it. The separate **SEL** button shows a reminder and keeps the current selection.
3. Use **OCT-** to cancel an action or return one level. Each menu remembers its own row. From the menu list, **OCT-** returns to Global from Advanced or to the previous stage view from TOOLS. **HOME** returns to LIST. A short **GLO** press returns to Global.

Advanced uses the current Prisma, Classic or Fractal skin. The synth keeps running when you open a section. You can check a setting without saving the project or restarting. Changes to sound controls affect the same instrument you hear on stage. Backing out of a page leaves those edits in place.

## Sections

| Menu | Group | Rows in SELECT order |
| --- | --- | --- |
| Advanced | Connections | Bluetooth, Wi-Fi, Radio, USB Audio |
| Advanced | Performance | Dynamics, Scenes |
| Advanced | MIDI | MIDI, MIDI Monitor |
| Advanced | Device | Battery |
| Advanced | Maintenance | Factory Reset |
| Tools | City Controls | Tempo, Sound |
| Tools | Layer Mix | Mixer, EQ, FX |
| Tools | Capture and Meters | Sampler, Meters |

Turn SELECT through SPARKS → VOCAL → SAMPLE → DRUMS in LIST, Mixer, EQ, FX and Meters. Layer selection follows the screen order. The clip belongs to the session. In Tempo, BPM Release, City BPM and Swing each belong to the selected city.

Start with MASTER low and host monitoring off. In TOOLS, Mixer, FX, EQ and Meters share one layer selection. Turn SELECT in any of them to change it. For example, LAYER BASS means the controls edit Bass. BASS + MIX means Meters shows the Bass peak alongside the stereo mix and limiting indicator. Turn **PRESETS** to change the city. ALGORITHM never acts as a second city selector; it changes a mode where one is exposed. In Meters, SELECT chooses the layer and PRESETS chooses the city. During playback, NEXT shows the queued destination until the next bar. Knobs 1–4 adjust the four rows from top to bottom. Dynamics settings remain global.

### Advanced · double-tap GLO

| Section | Controls and scope |
| --- | --- |
| Bluetooth | While off, SELECT chooses audio in, BLE MIDI in or headphones out. OCT+ starts the role and ENV stops it. |
| Wi-Fi | Turn SELECT to pick a network or enter a name. OCT+ accepts. OCT- cancels or backs out. |
| Radio | KNOB1 sets Radio volume (0–100%). OCT+ opens Wi-Fi settings when offline or starts the local page when connected. SELECT chooses a station. OCT+ requests it. ENV closes Radio. |
| USB Audio | Knob 1 sets host playback level from 0 to 100. Playback starts muted. Knob 2 selects the recording source. |
| Dynamics | Ducking. A drum hit temporarily lowers the bass or synth group. The controls are shared across cities. |
| Scenes | [Walk or randomize scenes](creative-tools.md#scenes) on bar boundaries. |
| MIDI | Turn SELECT to choose a target, press OCT+ to arm, then move a MIDI controller. OCT- cancels or goes back. ENV clears the mapping. |
| MIDI Monitor | [Diagnose clock, sync, traffic and notes](midi-monitor.md) on USB, TRS or BLE. |
| Battery | Read the estimated percentage and power state. CHARGING uses the charger registers. USB POWER means a supply or an active USB host was detected but the charger state is not reported. USB charging-only adapters require the hardware detector. The level is not a calibrated capacity reading. |
| Factory Reset | Last row. Back up first. OCT+ opens review, OCT− cancels, SEL erases user data and restarts. Keep power connected. [Reset scope](controls.md) |

### Dynamics · ducking

The earlier MASTER label indicated a shared setting. The default kick trigger makes room by lowering bass and synth levels. K1 adjusts the reduction, K2 the time to reach it, K3 the recovery time and K4 the recovery curve. Zero depth recalls the built-in reduction. In Studio → Dynamics, SOURCE selects the drum lane and TARGET selects both groups (0), bass (1), synths (2) or off (3). Vocal and Sample bypass this ducking.

### TOOLS · double-tap FX

| Section | Controls and scope |
| --- | --- |
| Tempo | KNOB1 switches BPM Release between AUTO and MANUAL. KNOB2 sets City BPM (60–240) and KNOB3 sets Swing (0–40%). Each setting belongs to the current city. |
| Sound | SELECT chooses Bass Mode or Lead Mode. ALGORITHM switches HOLD / ALIEN for this city. Choose Layer Edit and press OCT+ for the instrument editor. EDIT returns to Sound. |
| Mixer | Volume, pan, filter and resonance for the selected layer. Volume zero mutes the layer. Raising volume can start it again. |
| EQ | Low, low mid, high mid and high, from −9 to +6 dB. |
| FX | Reverb, delay, phaser and drive for the selected layer. |
| Sampler | [Capture and edit](creative-tools.md#sampler) a network clip. FX opens the selected Sample effect strip; NORMAL, GRAIN and LORENZ are playback choices in Sampler → SOUND. |
| Meters | Read the layer peak, left and right master peaks and limiting indicator. The knobs leave the mix unchanged. |

**Scope.** Mixer, FX, EQ, Dynamics and Meters use the instrument's own signal path. The RC1 router's six output routes, separate effects presets and visualizers belong to the archived version. MIDI opens the same learn page as GLO → MIDI LEARN. Verify radio, USB and audio performance on a physical FM-1 using the [device test plan](hardware.md).

## Layer processing

In Layer Mixer, FX and EQ, SELECT or ALGORITHM steps through all eight strips without changing playback modes. In Meters, use SELECT. The FX page shows the scene. REC stores the current effects for this scene, AUTO indicates an override and ENV removes it. See [session routing and automation](creative-tools.md#mixing-all-eight-layers).

## Connecting external audio

**Bluetooth roles.** Start with Wi-Fi off. While Bluetooth is off, turn SELECT to choose a role. Use OCT+ to start BLE MIDI input or to scan for [headphones](bluetooth-out.md). Choose a device with SELECT, then press OCT+ to connect. Use ENV to stop and allow teardown to finish before switching. Pairing and sustained playback need physical confirmation.

**BLE MIDI I/O (opt-in development lab).** Build with `DINGHY_DEFS=-DMDMA_BLE_INTEROP_LAB=1`; ordinary builds retain the existing input-only BLE UI and clock selection. Do not distribute a lab image as the stock release. Choose the MIDI role and connect an external BLE-MIDI central, such as a compatible Cardputer running LittleSeed. No browser is needed for this MIDI link. The central must subscribe to the BLE-MIDI characteristic notifications. Local note events already sent by the instrument to MIDI output are also sent to the subscribed central; incoming MIDI is not forwarded back as MIDI Thru. If the outgoing queue overloads, queued notes are dropped and the affected output channels get All Notes Off before normal traffic resumes. The central must clear only its BLE-owned notes when unsubscribing or losing the link. For synchronized playback, select **GLO → CLOCK → BLE FOLLOW** after enabling BLE MIDI I/O. Set LittleSeed to clock leader. The FM-1 follows Start, Stop, Continue and 24 clock pulses per quarter note from BLE only; USB and TRS timing are monitored but do not control playback while BLE is selected. Link loss or input queue overload releases BLE-owned notes and stops the selected clock without resetting its position; clock silence stops playback after 500 ms. Pulses alone never resume playback. Choose Start to reset or Continue to resume. BLE clock selection is for this session only; earlier persisted clock preferences remain compatible. For the reverse direction choose **BLE LEAD** and set LittleSeed as follower. Select the leader role while stopped, with LittleSeed subscribed; if selected while playing, stop all sequencer layers and restart. The next actual native bar downbeat emits Start and the first Clock, then 24 pulses per quarter from the 44.1 kHz render phase. A native stop or leaving the role sends Stop; the internal engine has no phase-preserving pause so this mode does not send Continue. A link or notification loss stops the receiving transport by its source-local disconnect policy; an overfull or stale handoff sends Stop where the link permits, then waits for a fresh local stop/start. Never switch both devices to leader. Clock timestamps are generated from render offsets, not display cadence; physical BLE jitter and receiver audio alignment still need a loopback bench. Radio and MIDI cannot be used together for the initial Bluetooth test. The separate host lab suite (`firmware/tests/ble-interop-lab.sh` with prepared Dinghy and pinned router checkouts) exercises the selectable clock, BLE encoder/decoder and stack; pairing, latency and sustained audio on the two physical instruments remain unverified.

**Bluetooth Classic.** Open Bluetooth, press OCT+ to enable it, then press OCT+ again to start pairing. On your phone, choose **FM1 BT Receiver** within 60 seconds. The native receiver targets SBC stereo at 44.1 or 48 kHz. It mixes at half level with the instrument. OFF disables the receiver and frees the radio for Wi-Fi. READY keeps pairing closed but allows a known phone to reconnect during this session. The paired list records devices seen during this session. Check CONNECTED for the current link. PAIRING opens discovery for up to 60 seconds. CONNECTED requires a secure audio link. CLOSING means the radio is still shutting down. Up to four paired audio sources appear with the last four hexadecimal digits of their Bluetooth address. They are held in RAM. Pair again after power cycling.

**USB Audio.** Set host playback to 16-bit stereo at 44.1 kHz. Raise knob 1 slowly. Recording on the computer uses 16-bit stereo at 44.1 or 48 kHz. The monitor mixes host playback after the recording tap so the host return stays out of its own recording.

**Wi-Fi.** Use a private 2.4 GHz WPA2 test network. Turn SELECT to choose characters, then press OCT+ to enter each one. Choose DELETE to erase or DONE to finish. Select a saved network to join, edit or forget it. Avoid sharing network names, connection details or flash contents. Bluetooth and Wi-Fi share one radio. Use one at a time for the first test. Concurrent SBC reception and Wi-Fi is experimental. Headphones require Wi-Fi off. If RADIO POWER CHECK FAILED appears, the firmware could not confirm the regulator settings and kept the radio off. Stop the test and record the build and message.

## Radio

**Connect** in the browser enables audio for commands from the FM-1. Choose a station on the instrument and press OCT+. If the browser blocks playback, press Play once in the tab. The Hub links to City Designer and [Live Visual](live.md). The local Radio connection and USB MIDI recording can run together.

1. Disable Bluetooth and join a trusted private network in **Advanced → Wi-Fi**. If the UDP receiver is running, select **STOP UDP AUDIO** first.
2. Highlight **OPEN RADIO** and press **OCT+** to open the Radio page directly, or start **Advanced → Radio** with **OCT+**. The Radio page shows the temporary address and six digits. Type the full `http://` address in a browser on the same Wi-Fi, without an extra port. Client isolation on a guest network can block this connection. The two routes share a browser session. The Radio screen also lets you request stations or stop the audio.
   - **OCT-** returns without stopping playback (to Wi-Fi if opened from there). **OPEN RADIO** brings the page back. **ENV** on Radio closes the session and clears its code.
   - The browser reuses the splash artwork. After login it follows the skin and active city color. The browser receives a skin flag and RGB565 accent, without the name of the city or network.
   - Hover over **?**, focus it with the keyboard or tap it for help. The link to MDMA on GitHub opens the source.
3. Start with MASTER low. Try a local WAV first, then select **Nightride**, **FIP** or **FIP Electro** and press **Play**. **Find** sends a station name to Radio Browser. Only direct HTTPS streams appear. If multiple streams share a name, the player numbers the alternatives. Repeating a search keeps one entry per address. Some stations restrict regions, block browser audio or change their stream address. A failed request leaves the station stopped.
4. Keep the browser tab in the foreground. The phone or computer decodes the audio and sends 44.1 kHz, 16-bit stereo PCM. The FM-1 plays it with the synth and can send it to USB via MIX or RADIO. No companion install is required. A browser that suspends audio in the background interrupts playback.
5. On the FM-1, turn SELECT and press OCT+ to request a preset or STOP AUDIO. BROWSER returns source selection to the page. For the first playback, tap Play in your browser. OCT- leaves playback running. **ENV** closes Radio, clears its code and stops the browser stream. Changing network or losing Wi-Fi closes the page.

Hold **GLO** and tap **HOME** to open this page directly. **KNOB1** adjusts only the browser Radio contribution, independently of MASTER. The bar beside it shows the Radio signal at that level and does not include the other layers. It starts at **100%** after power-up, matching the original level. **0%** mutes Radio without stopping it or changing the raw input recorded by Sample. Hold **PLAY** and tap **HOME** to pause or resume the paired browser’s current source from any page. A local file resumes from its paused position; a live station may reconnect at its live point. The knob does not affect the UDP receiver or the Bluetooth input.

**Record from Radio.** Press REC on the main Radio page to open [CAPTURE](creative-tools.md#sampler). OCT- returns to Radio after capture. If you opened Radio from EMPTY SAMPLE, another OCT- returns to that row. If you entered from Wi-Fi, it returns to Wi-Fi.

**Search from the FM-1.** Pair the browser, turn SELECT to **SEARCH STATIONS**, then press OCT+. In the keyboard, SELECT chooses a character, OCT+ inserts, ENV deletes, REC clears and SEL submits. The search uses the same Radio Browser directory as the Hub. Radio keeps playing while you browse. The screen counts supported matches returned by the directory and displays up to six. Turn SELECT to browse, OCT+ to play the highlighted station and OCT− to go back. The tab must stay paired; some stations need a Play gesture or block browser playback.

Network audio pauses the automatic save timer. Stop audio and allow 33 seconds of silence for autosave. The local HTTP service starts only on request. One browser address at a time can send audio. After six seconds without valid requests it releases the address. After two minutes without valid requests it closes. The page polls while connected. HTTP is unencrypted. Keep the code private, never expose port 80 to the internet and use ENV when finished. This page has no firmware update, project write or Wi-Fi credential endpoint. Station names and file labels are temporary. UDP audio and browser audio share the network input. Stop one before starting the other.

## Direct PCM input

**Local playback.** After joining, close the web session with ENV, then choose **UDP AUDIO FROM COMPUTER** and press OCT+ to open UDP port 49152. LISTENING means the FM-1 is waiting for raw audio from a program such as FFmpeg on your computer. Web browsers use the login address above. Send 44.1 kHz stereo PCM in packets of up to 512 bytes. On a trusted computer, replace `FM1_IP` with the displayed address and run the following command.

```sh
ffmpeg -re -i "song.mp3" -ac 2 -ar 44100 -f s16le "udp://FM1_IP:49152?pkt_size=512"
```

Select STOP UDP AUDIO to end listening. This stream has no authentication or encryption. Keep it on a private network. Wait for pending settings writes before powering off.

## RC1 archive

Everything below describes the older **0.8.6-rc1** firmware, including its separate applications, screenshots and return shortcut.

<details>
<summary>Show RC1 instructions and checks</summary>

[Test build](../downloads/v0.8.6-rc1/README.md) · [Instrument controls](https://github.com/mdmarinato/MDMA/blob/f4600c1ff6d4d15b9d20ac9c9f1c2f13e5738cf8/docs/controls.md) · [Review before release](release-review.md#rc1-archive) · [Source and credits](../firmware/notices/README.md)

The official 0.8.5 download does not include this menu. Use a backed-up test project. Turn MASTER down before switching. The instrument, Audio Router and Wi-Fi take turns running on the FM-1. Router FX process incoming audio. They do not sit on the synth's master bus. The Wi-Fi receiver does not feed the router.

## Enter and return

1. Stop the layers, release the keys and wait for any pending save or restore. From LIST, black key 11 silences active layers. PLAY stops both Drums and Bass if either is active, or starts both if stopped. For unsaved changes use SAVE → MAIN SAVE → ALL CITIES and wait for verification.
2. Tap **GLO**, turn **SELECT** to **ADVANCED** and press **SEL**. The list has eight destinations. Turning SELECT only moves the highlight. Hold GLO on a row to read its controls.
3. Press **SEL** to review. **OCT-** cancels. **OCT+** confirms the restart. A blocked request leaves the instrument running and shows the reason. HOME returns to LIST before launch.
4. In either additional mode, hold **HOME + GLO** together for one second, then **release both** to restart the instrument. Save router preferences and edited presets first. Expect USB to disconnect and reconnect. Session choices such as the skin, temporary city colors and RECORD MONITOR reset. Saved projects stay on the device.

## What opens

Captured from the test package at 240 × 240 in FM-1 Emu. The device statuses and meters here are simulated.

| Before switching | Help on Wi-Fi |
| --- | --- |
| ![Bluetooth restart confirmation](screens/advanced-review.png) | ![Wireless help and return shortcut](screens/advanced-help.png) |

| Bluetooth settings | Wi-Fi scan |
| --- | --- |
| ![Bluetooth settings](screens/advanced-bluetooth.png) | ![Local network scan](screens/advanced-wifi.png) |

| Mixer | USB output |
| --- | --- |
| ![Four-channel router mixer](screens/advanced-mixer.png) | ![USB return selection](screens/advanced-usb.png) |

| FX chain / EQ | Dynamics |
| --- | --- |
| ![Five-band EQ](screens/advanced-eq.png) | ![Peak limiter](screens/advanced-dynamics.png) |

| MIDI controller | Visualizers |
| --- | --- |
| ![MIDI settings](screens/advanced-midi.png) | ![Stereo meters](screens/advanced-meters.png) |

## Wireless

### Bluetooth

Opens Settings on **Bluetooth**. A fresh router has Bluetooth on and SBC and AAC selected. Turn ALGORITHM and press SAVE to apply a change. Hold OCT+ for one second to pair a phone. Yellow means pairing. Tap OCT+ to stop. Exit MIDI controller mode first. With two sources connected only one streams at a time. Starting the other requests a pause from the first. Disconnect one to open a pairing slot.

To change codecs, select **Bluetooth codecs** and press SEL. Turn SELECT to move and press SEL to toggle. OCT- cancels, OCT+ accepts the list, then SAVE applies it. The receiver code also supports aptX, aptX HD and stereo LDAC at 44.1 or 48 kHz. Codec choice depends on the source. AAC may reduce the display to meters. LDAC can free spectrum memory first. Physical codec negotiation and switching still need verification.

### Wi-Fi

Opens a scan for **2.4 GHz WPA2 Personal** networks. Turn SELECT, press SEL to join or choose ENTER NETWORK NAME. Type with the first 26 piano keys, counting white and black keys in order. G5 deletes. Hold OCT- for capitals or OCT+ for the digits and symbols shown. SEL submits, HOME cancels. Names take 1–32 characters and passwords 8–63. The keyboard has a limited symbol set. Use a separate test network if necessary. The browser can remember four networks. EDIT replaces the password. SAVE on a known network opens the removal prompt. OCT- cancels and OCT+ forgets. If SAVE FAILED appears, a previous credential can remain in flash. Check again after a restart.

When an IP address appears, press PLAY to listen. From a trusted computer on the same network replace `FM1_IP` with the displayed address and send a file with FFmpeg.

```sh
ffmpeg -re -i "song.mp3" -ac 2 -ar 44100 -f s16le "udp://FM1_IP:49152?pkt_size=512"
```

Press PLAY again to close the port. LISTENING waits for samples. PLAYING means the buffer has filled. The format is signed 16-bit little-endian stereo PCM, 44,100 Hz, up to 512 bytes per UDP datagram. Network loss can cause gaps. There is no internet station directory, Bluetooth retransmission, file transfer or over-the-air firmware service in this control.

**Privacy.** Local UDP audio has no sender authentication or encryption. The first active sender holds the stream until a two-second gap. Use a private network. Keep network names, derived connection keys, pairing records and flash dumps private. Typed passwords are masked. The Wi-Fi screen reader announces public labels and status only. Forgetting removes a profile from the active list. It does not certify secure erasure of earlier flash records.

## Audio Router

The other seven entries, including Bluetooth, are shortcuts into one router. **GLO** opens its mixer, **EDIT** opens Settings, **FX** selects the processor pages and **HOME** opens the meters and cycles views. These shortcuts apply inside the router. Hold GLO for instrument help before entering it.

| Destination | How to use it |
| --- | --- |
| Mixer | K1, K2 and K3 adjust USB input, Bluetooth input and USB output. MASTER controls local volume. PLAY mutes Master. F3, G3, A3 and B3 mute the four strips. F4, G4, A4 and B4 solo them. |
| USB output | Connect a USB audio host. Turn ALGORITHM to choose Off, USB In, Bluetooth In or Master. The three sources have raw and post-FX versions. SAVE applies the route. USB OUT defaults to Off. Start recording on the host. Disable software monitoring on loopback to avoid feedback. |
| FX chain / EQ | Hold FX for one second to enable the chain, initially bypassed. Tap FX to alternate processors. SEL bypasses one processor. SELECT chooses a band or output gain. ALGORITHM sets the filter type. K1 controls frequency or output gain, K2 gain or slope, K3 resonance. |
| Dynamics | EDIT → Dynamics mode → SAVE selects Peak Limiter or LM-Maximizer. K1, K2 and K3 set input gain, release and ceiling for the limiter. For the maximizer K1 sets threshold, release is automatic and K3 sets ceiling. Both share one bypass. |

Each of the three processors has eight independent working presets. PRESETS changes slots immediately. SAVE then OCT+ writes the current slot. Hold SAVE for one second to request initialization. OCT- cancels either prompt. Unsaved changes disappear on reboot.

USB audio is class compliant, stereo in and out at 16 bits and 44.1 kHz. Test direct monitoring at low volume before enabling a return. See the [pinned router controls](https://github.com/maxravedj/fm1-audio-router/blob/db71f370aa3b327e298b818855ba952dd3b9948f/docs/CONTROLS.md).

## Tools

- **MIDI controller** opens the MIDI setting. Enable it, SAVE, connect USB and press REC to enter or leave. The keys send notes and the encoders send absolute control changes. OCT- and OCT+ shift up to three octaves. Press both to reset. Leaving stores positions and transposition. MASTER still controls audio. The instrument's GLO → MIDI LEARN assigns incoming controls instead.
- **Visualizers** opens Home. HOME cycles available meters, waveforms, spectrum and vectorscope. SELECT changes the source. K1 adjusts the waveform window. K1 and K2 set the spectrum range and K3 sets decay. EDIT offers colors and automatic scaling. A mono signal appears vertical in the vectorscope.

</details>

### BLE musical note interoperability (lab)

Use an explicit channel map when sending LittleSeed sequencer events to the
FM-1. MDMA follows its native instrument routing, not a General MIDI drum
kit. Channel numbers in this table are conventional MIDI 1–16.

| MIDI channel | Native destination |
| --- | --- |
| 1 | Drum one-shots: note modulo 6 selects KICK, HAT, OPEN, CLAP, PERC, NOISE. Suggested LittleSeed profile: kick 36, clap 39, snare 45 (same clap lane), closed hat 37, open hat 38, shaker 41, percussion 40. |
| 2 | Bass, held-note stack |
| 3 | Sparks, one-shot |
| 4 | Lead, held-note stack |
| 5 | Atmosphere/pad, held-note stack |
| 6 | Vocal, one-shot |
| 7 | Short-sample CHOP if available, otherwise mono note path |
| 8–16 | Existing single-voice fallback; not extra polyphonic monitor voices |

On held layers the original instrument uses last-note priority, shared with
the hardware keys and other MIDI ports. Releasing a BLE note restores the
previous owner if one exists. The fallback voice retains its original
single-voice behavior. One-shot drums, sparks, vocal and CHOP complete
naturally; Note Off does not truncate an already triggered sample. The
existing drum trigger is not a full GM velocity-sensitive kit.

Note Off, note-on with velocity zero and CC123 clear only the matching BLE
source ownership, including when the MIDI channel selection was changed
while a note was held. New attacks still respect the channel filter. BLE
session loss clears exactly its 16 channel owners and no manual, USB or TRS
keys. Clock selection is independent of note ownership: the BLE follower's
Stop does not forcibly release manually held remote notes, and BLE leader
ignores incoming transport as an engine control. Receive traffic is not
echoed into MIDI output.

The LittleSeed receiver can optionally monitor remote notes in its own
eight-voice sine monitor (separate from the native sequencer). This is not
the same voice model as MDMA's native channel routing. Do not infer
identical timbres or polyphony across devices. In the tested LittleSeed
follower revision, local sequencer note transmission is separate work;
the cross-device host trace exercises its actual wire codec for input
note packets, not a claim that this revision sends native sequencer notes.

For a host cross-device rehearsal:

```sh
ASAN_OPTIONS=detect_leaks=0 firmware/tests/ble-cross-device.sh \
  <pinned-router> <LittleSeed-local-checkout> <prepared-Dinghy> \
  56b447621987cd5f90759a52749f903475cd995e
```

The command uses the exact committed LittleSeed codec, independent remote
monitor and Terminal follower engine, the pinned FM-1 BLE codec, and the
actual MDMA native MIDI dispatch/held-note engine extracted into the host
panel fixture. Tests cover both directions' wire messages, native drum
lane mapping, note-off and CC123 through a filter change, competing source
ownership, selected and unselected clock transport, disconnect/overflow,
no MIDI echo, remote monitor release and actual LS follower transport.
The old dispatch failed the channel-filter release regression before the
correction. This is a host reproduction, not a physical pairing or latency
measurement.

Canonical stock SHA-256 remains
`fe5bd26058ab56d20993802d49152d4d7a090124a910f16f6cda59e982649b0d`.
The BLE-only lab package for the narrow release correction linked as
`6c662bb8e2321221987462eaf0bbbc70fdd57df606286c5db4afa0e6e23e8009`:
518224/581564 B application, 96952/98304 B data+BSS, 23856/24576 B RAM
code/loop, and 298436/344064 B pool. No native-radio flag or hardware flash.

#### Actual reciprocal sequencer rehearsal

The subsequent LittleSeed note-TX revision
`72f0a957397ed93a32aa3fd16fe55463d2091dfa` adds the explicit leader-only
`ble tx notes on` workflow (choose leader and TX before connecting;
if already playing, stop then start to arm). Its factory scene generator,
native Player, note gate/refcount owner, clock owner and 20-byte BLE
packetizer can be exercised directly with:

```sh
ASAN_OPTIONS=detect_leaks=0 firmware/tests/ble-sequencers-cross.sh \
  <pinned-router> <LittleSeed-local-checkout> <prepared-Dinghy> \
  72f0a957397ed93a32aa3fd16fe55463d2091dfa
```

The ASan/UBSan host trace generated LittleSeed's actual study D1 sequence,
not a hand-built note list. LittleSeed leader → native FM-1 follower
delivered 48 balanced note-on/off pairs (22 native drum hits), 210 clocks,
249 packets (FNV trace `2b8821f0`), with 84,992 LittleSeed native PCM
frames identical to the non-TX control. Both a filter change during an
actual held-note pause and normal pause/continue/stop clear the remote
owners without disturbing the FM-1's local/TRS/USB held keys. The FM-1
audibly sequenced a host-programmed native Bass/Lead pattern and its
actual local melody export sent 10 balanced return-note pairs to the
LittleSeed independent monitor. There was no immediate retransmission
of received packets; FM-1 follower sent no clock/transport upstream.

In the reverse valid role, the native FM-1 leader's render-phase clock
and programmed melody export delivered 92 clocks and four balanced
local melody note pairs (95 packets) to LittleSeed's actual Terminal
follower and independent monitor. LittleSeed follower local note TX
remained silent. Stop released the native output notes and halted
follower position until a real start. This intentionally does not make
both instruments clock leaders at the same time.

**Current AUTO export limitation:** MDMA's existing melody-output event
publishes explicit programmed steps and positive generated phrase
notes. Some untouched stock AUTO bass/lead paths audibly play but don't
publish explicit MIDI note events. The reciprocal trace therefore
programs real native Bass/Lead steps (notes, ties and rests), rather than
inventing MIDI notes for unreported AUTO audio. Drums and effects retain
their original native behaviors. Host wiring and generated note
ownership are verified; physical RF timing, audio alignment and sustained
performance still require the two instruments.
