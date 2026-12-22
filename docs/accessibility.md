# USB accessibility for FM-1

## USB display and voice in MDMA 1.0.0

The feature baseline is historical. The current firmware download is separate below; physical validation remains open.

Use the [stable MDMA 1.2.5 release](https://github.com/mdmarinato/MDMA/releases/tag/v1.2.5) and a USB data cable. The [FM-1 Reader](https://charlesvestal.github.io/fm1-reader/) runs in desktop Chrome or Edge and uses Web MIDI with System Exclusive access. For the recorder, use [Live Visual](live.md) matching your firmware.

[Android Big Screen](https://github.com/pfkellogg/fm1-big-screen-android) uses Big Screen v2. [FM1Mirror on iOS](https://github.com/davidpryan/FM1Mirror) requests the fm1-base display protocol. Connect one viewer at a time by USB MIDI. The mirror is read-only. Private wireless pages are hidden. The screen saver waits while Reader or a mirror is active. Host tests decoded the picture with the clients' Java and Swift code. Cables, phones and physical performance need validation.

The [Vocal instrument](creative-tools.md#vocal) and the optional spoken intro use local synthesis. Reader supplies spoken navigation through the connected computer.

<a id="usb-display-and-voice-in-099"></a>

**Previous firmware.** Reader and Big Screen were first shared in [0.8.6-rc7](../downloads/v0.8.6-rc7/README.md) and are also available in the 0.9.6 test build and [0.9.9 Beta](https://github.com/mdmarinato/MDMA/tree/v0.9.9). They are not available in 0.8.5 or the earlier 0.8.6-rc5 test build. See the [archived Portuguese tutorial for 0.9.6](leitor-pt-BR.md).

For synchronized video and MIDI or Reader events, see [Live Visual](live.md). Close the separate Reader before connecting the recorder.

## Listen with FM-1 Reader

1. Use a USB data cable to connect the FM-1 to a computer running Chrome or Edge.
2. Open [FM-1 Screen Reader](https://charlesvestal.github.io/fm1-reader/) and choose Connect. Allow MIDI System Exclusive access for a trusted reader. Select MDMA FM-1 if prompted.
3. Use speech on the computer or forward announcements to a screen reader. The instrument sends English text. Speech never enters the synthesizer output or a USB recording.
4. Turn SELECT through Global and Advanced. Listen for the highlighted setting and value. On the instrument and in Mixer, FX, EQ and Dynamics, turn one knob to hear its parameter. Hold GLO to read the current help. On the Reader page, W requests the full screen, A repeats the last announcement and S stops speech.
5. In the sequencer, change lanes and hold a step. Drum lanes report active steps. Melodic steps report notes, automatic steps, rests and ties.

The [Reader v1 protocol](https://github.com/charlesvestal/fm1-reader/blob/82740319ad4b0e48856e15b5f5ef65d0d555834d/PROTOCOL.md) uses the existing USB MIDI port. Announcements use the reader's built-in speech rules. The device sends the first description after HELLO, supports WHERE and BYE, and stops after five seconds without another HELLO. Knob updates settle for 120 milliseconds. Continuous turns can speak every half second. Animated meters are not spoken continuously.

## Enlarge the display

Open [FM-1 Big Screen](https://github.com/pfkellogg/fm1-big-screen) on the computer and choose the connected FM-1. Use an application version that requests Big Screen v2. Keep MDMA installed. The instrument sends the current 240 by 240 display over USB MIDI. Prisma, Classic and Fractal use the same path. Choose the zoom or high-contrast view in the computer application.

The firmware responds to the [v2 handshake](https://github.com/pfkellogg/fm1-big-screen/blob/4302261/src/bigscreen2.rs), sends changed RGB565 rectangles and marks the end of each frame. It accepts no remote button commands. The stream expires three seconds after the last HELLO. On systems with exclusive MIDI ports, close other MIDI software or try one client at a time.

## Privacy and limits

The mirror blanks the Bluetooth, Wi-Fi and Radio detail pages. Reader uses neutral prompts there. Network names, typed characters, file names, device identifiers, addresses and pairing codes stay off both USB accessibility channels. Wi-Fi entry can require sighted help. Connecting a trusted client reveals the remaining screen content, including custom city names. Disconnect viewers before transferring a project or updating firmware.

Use a spare project for the first hardware pass. Check focus order and speech with a player who uses a screen reader, including all three skins, errors and confirmations. Check the mirror during rapid changes, MIDI playback and USB recording. Verify that the private pages stay blank, disconnection stops messages and the instrument responds normally with no viewer connected. Host tests cannot establish real USB throughput, dropouts or accessibility on a physical unit.

## Development

Run `make quick`, `make check` and `make verify` against the [release digest](../firmware/release.sha256).

A local check passed the firmware test messages through the [Reader port parser](https://github.com/charlesvestal/fm1-reader/blob/82740319ad4b0e48856e15b5f5ef65d0d555834d/web/fm1ports.js). Both skins have regression tests for focus across section headings, repeated key names and reset confirmations.

The host harness decodes the display messages independently and compares all 57,600 pixels. It also checks changed tiles, a stalled USB queue, recovery from a full queue, speech focus, help, timeouts and private pages. Screen mirroring reserves 24 KiB in the existing pool for encoded updates. It uses no second full framebuffer.
