# MDMA Live · record an FM-1 performance

[Download MDMA-Live-Visual-1.2.7.html](https://github.com/mdmarinato/MDMA/releases/download/v1.2.7/MDMA-Live-Visual-1.2.7.html) · [MDMA 1.2.7 firmware](https://github.com/mdmarinato/MDMA/releases/tag/v1.2.7) · [USB accessibility](accessibility.md) · [Audio routing](advanced.md#connecting-external-audio)

If you already have MDMA 0.9.9 Beta, the [matching Live Visual companion from the tagged source](https://raw.githubusercontent.com/mdmarinato/MDMA/631b4bc4e947cc3ea88745d1c241439ee144cd0a/docs/live.html) remains available. The [beta source tag](https://github.com/mdmarinato/MDMA/tree/v0.9.9) is preserved; the old Release firmware asset is no longer available.

Record the instrument's display and optional USB audio together. Download timestamped MIDI, Reader announcements and markers to line up edits after the set. All recording and processing run locally in the browser.

## Connect the instrument

1. Install the firmware matching your copy of Live Visual. Use a USB data cable and close other display or Reader clients. The FM-1 can stay on Wi-Fi for Radio. The screen and event stream use USB MIDI.
2. Open the matching **Live Visual** HTML file in desktop Chrome or Edge. Web MIDI needs a secure context. If your browser blocks local files or disables MIDI on the Hub's HTTP address, use the localhost steps below.
3. Click **Find ports**, allow MIDI with SysEx for this trusted page, select the FM-1 as both input and output, then **Connect**. Wait until you see the FM-1 screen. Switch pages and check the image. **Full screen** gives a clean view for screen capture software.
4. For video alone, keep **Video only**. For USB sound, set **Advanced → USB Audio → USB Record** to **MIX** with knob 2. Choose **List audio inputs**, allow microphone access to reveal input names, then explicitly select the FM-1 audio input. This permission briefly opens the default input to list devices. Recording starts only when you press **Record**. Keep computer monitoring off to prevent feedback.
5. Make a short take and check the sound, video and sync in your editor. If USB sound is unavailable, select an interface connected to the FM-1 output or record audio separately in a DAW.

## Localhost fallback

Put the downloaded HTML in its own directory. Open a terminal there and run the following command with Python 3. On Windows, use `py` in place of `python3` if needed.

```sh
python3 -m http.server 8765 --bind 127.0.0.1
```

Open [the local capture page](http://127.0.0.1:8765/MDMA-Live-Visual-1.2.7.html) on the same computer. Keep the terminal open. Press Ctrl+C there when done. For a source checkout, serve the `docs` directory and open [live.html](http://127.0.0.1:8765/live.html). A managed computer may also have a policy restricting MIDI or audio access.

## Capture and edit

Click **Record**. Keep the tab visible. Press **M** or click **Add marker** during a transition. For external audio, trigger a short note near the start and again at the end so you can measure drift. Click **Stop and save**. Download each file before closing the tab or starting another take. Long recordings occupy browser memory. Split long sets into shorter takes and keep a separate audio master.

| File | Contents |
| --- | --- |
| WebM | The 240 × 240 LCD scaled to 720 × 720, VP8, up to 30 fps. Optional Opus audio uses the selected input. The image updates at the rate delivered by the instrument. |
| JSON | Milliseconds from the start of the take, optional audio flag and ordered events. Builds with MAP telemetry include its snapshots and changes under `map`. |
| CSV | The same timeline for spreadsheets and edit decisions. Potential formula cells are prefixed with an apostrophe. |

The `ms` column measures browser receipt time, with no compensation for USB or audio latency. For `CC`, `a` is the controller and `b` its value. For note events, they hold note number and velocity. Channels are numbered 1–16. A `marker` is a manual cue. A `frame` identifies a display update. Reader descriptions and continuation chunks are in `detail`.

**Rebuild the MAP later.** MDMA 1.0.0 and 0.9.9 Beta, each with its matching Live Visual companion, save a full MAP state at the start of a take, then send changes in city, scene, tempo, layer state, positions and mix/FX values. The JSON `map` object lists fields and layers in their playback order. Start with the full `values` array; each delta contains pairs of field indices and new values. On a later full record, replace your state. Coordinates ending in `Half` represent two pixels per unit; low/high pairs mean `low + 128 × high`. Flags mark running, moving MAP and static view. A sensitive Bluetooth, Wi-Fi or Radio page interrupts capture of MAP values until it is left; the next packet is a fresh snapshot. Video, audio and the event log remain separate. Older firmware still records video and normal events without a MAP track.

**Align a take.** Use device sample indices at 44,100 Hz for timing differences between MAP changes; they wrap at 32 bits. The separate `ms` field is browser receipt time, useful as a rough anchor, not sample-accurate audio sync. When you select an audio input, the first second can suggest a transient after quiet. An exported `syncCue.ms` is a suggestion, not an applied offset. Leave a little silence, play one short hit near the start, and repeat near the end if audio was recorded separately. Match those hits by ear or by waveform to check the starting offset and drift.

Only MIDI messages the FM-1 sends and changes announced by Reader are available. Reader waits for edits to settle and can group turns. The log cannot reconstruct every internal parameter, hidden page or automation curve. For precise edits check the synchronized screen and audio. The visual stream uses Big Screen v2. Bluetooth, Wi-Fi and Radio detail pages are blanked by firmware. Other imagery and text can contain project names or Vocal phrases. Review your files before sharing.

## Verification

Run `CHROMIUM=/usr/bin/chromium python3 firmware/tests/browser-live.py` with Python Playwright installed. The browser harness supplies synthetic MIDI and audio and tests decoding, the private-screen blank, WebM recording, timestamped exports and a cable disconnect. Real USB throughput, audio-driver support and long takes need an FM-1 test.

See [credits and licenses](licenses.md) for Big Screen by pfkellogg and FM-1 Reader by Charles Vestal.
