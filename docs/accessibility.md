# USB accessibility preview

This work is in the **source preview** after 0.8.6-rc5. RC5 remains the shared hardware test. It does not include Reader or Big Screen. Stable firmware remains 0.8.5.

## Listen with FM-1 Reader

1. Use a USB data cable to connect the FM-1 to a computer running Chrome or Edge.
2. Open [FM-1 Screen Reader](https://charlesvestal.github.io/fm1-reader/) and choose Connect. Allow MIDI System Exclusive access for a trusted reader. Select MDMA FM-1 if prompted.
3. Use speech on the computer or forward announcements to a screen reader. The instrument sends English text. Speech never enters the synthesizer output or a USB recording.
4. Turn SELECT through Global and Advanced. Listen for the highlighted setting and value. On the instrument and in Mixer, FX, EQ and Dynamics, turn one knob to hear its parameter. Hold GLO to read the current help. Request a repeat in the reader for a new description.
5. In the sequencer, change lanes and hold a step. Drum lanes report active steps. Melodic steps report notes, automatic steps, rests and ties.

The [Reader v1 protocol](https://github.com/charlesvestal/fm1-reader/blob/82740319ad4b0e48856e15b5f5ef65d0d555834d/PROTOCOL.md) uses the existing USB MIDI port. Announcements use the reader's built-in speech rules. The device sends the first description after HELLO, supports WHERE and BYE, and stops after five seconds without another HELLO. Knob updates settle for 120 milliseconds. Continuous turns can speak every half second. Animated meters are not spoken continuously.

## Enlarge the display

Open [FM-1 Big Screen](https://github.com/pfkellogg/fm1-big-screen) on the computer and choose the connected FM-1. Use an application version that requests Big Screen v2. Keep MDMA installed. This preview sends the current 240 by 240 display over USB MIDI. Prisma and Classic use the same path. Choose the zoom or high-contrast view in the computer application.

The firmware responds to the [v2 handshake](https://github.com/pfkellogg/fm1-big-screen/blob/4302261/src/bigscreen2.rs), sends changed RGB565 rectangles and marks the end of each frame. It accepts no remote button commands. The stream expires three seconds after the last HELLO. On systems with exclusive MIDI ports, close other MIDI software or try one client at a time.

## Privacy and limits

The mirror blanks the Bluetooth, Wi-Fi and Radio detail pages. Reader uses neutral prompts there. Network names, typed characters, file names, device identifiers, addresses and pairing codes stay off both USB accessibility channels. Wi-Fi entry can require sighted help. Connecting a trusted client reveals the remaining screen content, including custom city names. Disconnect viewers before transferring a project or updating firmware.

Use a spare project for the first hardware pass. Check focus order and speech with a player who uses a screen reader, including both skins, errors and confirmations. Check the mirror during rapid changes, MIDI playback and USB recording. Verify that the private pages stay blank, disconnection stops messages and the instrument responds normally with no viewer connected. Host tests cannot establish real USB throughput, dropouts or accessibility on a physical unit.

## Development

Run `make quick`, `make check` and `make verify`. The [internal preview digest](../firmware/preview.sha256) takes precedence for builds and emulator runs on this branch. The [candidate digest](../firmware/candidate.sha256) still points to the public RC5 test. Remove the preview manifest when promoting an approved candidate.

A local check passed the firmware test messages through the [Reader port parser](https://github.com/charlesvestal/fm1-reader/blob/82740319ad4b0e48856e15b5f5ef65d0d555834d/web/fm1ports.js). Both skins have regression tests for focus across section headings, repeated key names and reset confirmations.

The host harness decodes the display messages independently and compares all 57,600 pixels. It also checks changed tiles, a stalled USB queue, recovery from a full queue, speech focus, help, timeouts and private pages. The preview reserves 24 KiB in the existing pool for encoded updates. It uses no second full framebuffer.
